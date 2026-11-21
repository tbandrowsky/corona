#pragma once

/*
	Server-side model runs.

	A model (sys_model) names a model_type.  A model type is a C++ class derived from
	model_instance, registered with model_host::register_model_type.  start_model creates
	a run (sys_model_run) and an instance; the instance then runs as a job on the
	global_job_queue thread pool:

	  - send_message puts input in the run's inbox and wakes the run's job
	  - the scheduler thread also wakes each run every tick_seconds, so models can
	    advance time with no input
	  - one job per run is ever in flight, and every call into the instance
	    (start, on_message, tick, get_state, stop) is made under the run's lock,
	    so a model_instance doesn't have to be thread safe

	A model is the thing you design (a sys_model pointing at a game definition object).
	Starting it is renting it: the server copies the definition into a new instance object
	owned by the run, and the model_instance plays against that copy.  save() is called
	every save_seconds and when the run stops, and what it returns is written back to the
	instance object, so the rented copy keeps its progress.

	Players are identified by player_key: the login that sent the message (taken from
	the token by the server, so it can't be spoofed) plus the input device the client
	says it came from (keyboard, gamepad0..gamepad3).  One family login can seat several
	players, one per game pad.
*/

namespace corona
{

	class player_key
	{
	public:
		std::string user_name;
		std::string input_device;

		std::string to_string() const
		{
			return user_name + "/" + input_device;
		}

		bool operator < (const player_key& _other) const
		{
			return std::tie(user_name, input_device) < std::tie(_other.user_name, _other.input_device);
		}

		bool operator == (const player_key& _other) const
		{
			return user_name == _other.user_name and input_device == _other.input_device;
		}
	};

	class corona_database;

	/// <summary>
	/// What a model instance works with.  Filled in by the host before start().
	/// token is the renting user's own token, taken from their model/start request, so the
	/// instance acts in the database with exactly that user's authority.  Tokens expire, so
	/// whenever the renting user sends input with a token that expires later, the run swaps
	/// it in.  It is kept in memory only, never saved.
	/// </summary>
	class model_context
	{
	public:
		corona_database* db = nullptr;
		std::string token;
		std::string user_name;
		std::string team_name;
		std::string run_key;
		std::string instance_class_name;
		int64_t instance_object_id = 0;

		// a database request carrying the renting user's token: { "token": ..., "data": _data }
		json request(json _data) const
		{
			json_parser jp;
			json payload = jp.create_object();
			payload.put_member(token_field, token);
			payload.put_member(data_field, _data);
			return payload;
		}
	};

	static bool is_valid_input_device(const std::string& _device)
	{
		static const std::set<std::string> devices = { "keyboard", "gamepad0", "gamepad1", "gamepad2", "gamepad3" };
		return devices.contains(_device);
	}

	class model_instance
	{
	public:
		// database, renting user, team and run; set by the host before start()
		model_context context;

		virtual ~model_instance() = default;

		// called once, before any message.  _model is the sys_model, _run the sys_model_run,
		// _instance the rented copy of the game definition (empty if the model has none).
		virtual void start(json _model, json _run, json _instance) { }

		// instead of start() when a rental is reopened (model/resume/): _instance is the copy as
		// last saved by save(), so load it rather than building the game again.
		// The default just calls start().
		virtual void resume(json _model, json _run, json _instance) { start(_model, _run, _instance); }

		// one input event from one player
		virtual void on_message(const player_key& _player, json _message) = 0;

		// called about every tick_seconds while the run is active
		virtual void tick(double _delta_seconds, double _elapsed_seconds) { }

		// a snapshot for clients; called after messages and from status requests
		virtual json get_state() = 0;

		// what to write back to the instance object; an empty object means nothing to save.
		// Keep object_id on child objects you loaded, or they are saved as new children.
		virtual json save() { json_parser jp; return jp.create_object(); }

		// called once when the run stops, after the final save()
		virtual void stop() { }
	};

	using model_instance_factory = std::function<std::shared_ptr<model_instance>(json _model, json _run)>;

	/// <summary>
	/// Built-in model type "relay": seats players as they send input and keeps the most recent
	/// messages in its state.  Good for testing the plumbing, and as a starting point.
	/// </summary>
	class relay_model : public model_instance
	{
		json_parser jp;
		json players;
		json recent;
		int64_t message_count = 0;
		double elapsed = 0.0;
		const int max_recent = 50;

	public:

		virtual void start(json _model, json _run, json _instance) override
		{
			players = jp.create_object();
			recent = jp.create_array();
		}

		virtual void on_message(const player_key& _player, json _message) override
		{
			std::string key = _player.to_string();
			if (not players.has_member(key)) {
				json p = jp.create_object();
				p.put_member(user_name_field, _player.user_name);
				p.put_member("input_device", _player.input_device);
				players.put_member(key, p);
			}
			json entry = jp.create_object();
			entry.put_member("player", key);
			entry.put_member("message", _message);
			entry.put_member_double("elapsed", elapsed);
			recent.push_back(entry);
			while (recent.size() > max_recent) {
				json trimmed = jp.create_array();
				for (int i = 1; i < recent.size(); i++)
					trimmed.push_back(recent.get_element(i));
				recent = trimmed;
			}
			message_count++;
		}

		virtual void tick(double _delta_seconds, double _elapsed_seconds) override
		{
			elapsed = _elapsed_seconds;
		}

		virtual json get_state() override
		{
			json state = jp.create_object();
			state.put_member("players", players.clone());
			state.put_member("recent", recent.clone());
			state.put_member_i64("message_count", message_count);
			state.put_member_double("elapsed", elapsed);
			return state;
		}
	};

	class model_run : public job
	{
	public:

		std::string run_key;
		std::string model_name;
		std::string team_name;
		std::string started_by;
		std::string instance_class_name;
		int64_t instance_object_id = 0;
		double tick_seconds = 0.05;
		double save_seconds = 60.0;

		// writes save() output back to the instance object; set by the host
		std::function<void(model_run&, json)> saver;

		std::shared_ptr<model_instance> instance;

		// set while the job is on the queue or running; cleared in get_next_job,
		// which the queue calls after execute and is its last use of this object
		std::atomic<bool> in_queue{ false };
		std::atomic<bool> stopping{ false };
		std::atomic<bool> stopped{ false };
		std::string error;

		static const int max_inbox = 1000;

	private:

		lockable run_lock;
		lockable inbox_lock;
		std::vector<std::pair<player_key, json>> inbox;
		timer clock;
		std::atomic<double> last_tick_elapsed{ 0.0 };
		double last_save_elapsed = 0.0;
		bool started = false;

	public:

		model_run() = default;
		model_run(const model_run&) = delete;
		model_run& operator=(const model_run&) = delete;

		// false if the inbox is full
		bool post(const player_key& _player, json _message)
		{
			scope_lock lock(inbox_lock);
			if (inbox.size() >= max_inbox)
				return false;
			inbox.push_back({ _player, _message });
			return true;
		}

		// queue this run's job if it isn't already queued
		void wake()
		{
			if (stopped.load())
				return;
			bool expected = false;
			if (in_queue.compare_exchange_strong(expected, true)) {
				global_job_queue->submit_job(this);
			}
		}

		bool due_for_tick()
		{
			return clock.get_elapsed_seconds_total() - last_tick_elapsed.load() >= tick_seconds;
		}

		// the renting user's token the instance acts with
		std::string get_token()
		{
			scope_lock lock(run_lock);
			return instance ? instance->context.token : std::string();
		}

		// swaps in a newer token for the renting user (see send_message); waits for any tick in progress
		void set_token(const std::string& _token)
		{
			scope_lock lock(run_lock);
			if (instance)
				instance->context.token = _token;
		}

		json get_state()
		{
			scope_lock lock(run_lock);
			json_parser jp;
			if (not instance or not started)
				return jp.create_object();
			try {
				return instance->get_state();
			}
			catch (std::exception& exc) {
				system_monitoring_interface::active_mon->log_warning(std::format("model run {0} get_state: {1}", run_key, exc.what()), __FILE__, __LINE__);
				return jp.create_object();
			}
		}

		virtual bool queued(job_queue* _callingQueue) override
		{
			return true;
		}

		virtual job_notify execute(job_queue* _callingQueue, DWORD _bytesTransferred, BOOL _success) override
		{
			job_notify notify;
			notify.shouldDelete = false;

			// nothing may escape: if execute throws, the queue never calls get_next_job and in_queue stays set
			try {
				run_once();
			}
			catch (std::exception& exc) {
				error = exc.what();
				stopping = true;
				system_monitoring_interface::active_mon->log_warning(std::format("model run {0} stopped by error: {1}", run_key, error), __FILE__, __LINE__);
			}
			catch (...) {
				error = "unknown error";
				stopping = true;
			}
			return notify;
		}

		virtual job* get_next_job() override
		{
			in_queue = false;
			return nullptr;
		}

	private:

		void run_once()
		{
			scope_lock lock(run_lock);

			if (stopped.load() or not instance)
				return;

			if (stopping.load()) {
				if (started) {
					save_now();
					instance->stop();
				}
				stopped = true;
				return;
			}

			double now = clock.get_elapsed_seconds_total();

			std::vector<std::pair<player_key, json>> batch;
			{
				scope_lock ilock(inbox_lock);
				batch.swap(inbox);
			}
			for (auto& item : batch) {
				instance->on_message(item.first, item.second);
			}

			if (now - last_tick_elapsed.load() >= tick_seconds) {
				double delta = now - last_tick_elapsed.load();
				last_tick_elapsed = now;
				instance->tick(delta, now);
			}

			if (save_seconds > 0 and now - last_save_elapsed >= save_seconds) {
				last_save_elapsed = now;
				save_now();
			}
		}

		// under run_lock
		void save_now()
		{
			if (not saver or instance_object_id == 0)
				return;
			try {
				json data = instance->save();
				if (data.object() and data.size() > 0)
					saver(*this, data);
			}
			catch (std::exception& exc) {
				system_monitoring_interface::active_mon->log_warning(std::format("model run {0} save: {1}", run_key, exc.what()), __FILE__, __LINE__);
			}
		}

	public:

		// called once, on the caller's thread, before the run is registered
		void begin(json _model, json _run, json _instance, bool _resume)
		{
			scope_lock lock(run_lock);
			if (_resume)
				instance->resume(_model, _run, _instance);
			else
				instance->start(_model, _run, _instance);
			started = true;
			last_tick_elapsed = clock.get_elapsed_seconds_total();
			last_save_elapsed = last_tick_elapsed.load();
		}
	};

	class model_host
	{
		lockable host_lock;
		std::map<std::string, model_instance_factory> factories;
		std::map<std::string, std::shared_ptr<model_run>> runs;
		std::function<void(model_run&, json)> saver;

		std::thread scheduler;
		std::atomic<bool> scheduler_running{ false };
		std::atomic<bool> shutting_down{ false };

		void scheduler_loop()
		{
			while (not shutting_down.load()) {
				std::vector<std::shared_ptr<model_run>> active;
				{
					scope_lock lock(host_lock);
					for (auto& r : runs) {
						active.push_back(r.second);
					}
				}
				for (auto& r : active) {
					if (r->stopped.load()) {
						// retire it once the queue is done with it
						if (not r->in_queue.load()) {
							scope_lock lock(host_lock);
							runs.erase(r->run_key);
						}
					}
					else if (r->stopping.load() or r->due_for_tick()) {
						r->wake();
					}
				}
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
			}
		}

		void ensure_scheduler()
		{
			bool expected = false;
			if (scheduler_running.compare_exchange_strong(expected, true)) {
				scheduler = std::thread([this]() { scheduler_loop(); });
			}
		}

	public:

		model_host()
		{
			register_model_type("relay", [](json _model, json _run) -> std::shared_ptr<model_instance> {
				return std::make_shared<relay_model>();
				});
		}

		model_host(const model_host&) = delete;
		model_host& operator=(const model_host&) = delete;

		~model_host()
		{
			shutdown();
		}

		void register_model_type(const std::string& _model_type, model_instance_factory _factory)
		{
			scope_lock lock(host_lock);
			factories.insert_or_assign(_model_type, _factory);
		}

		void set_saver(std::function<void(model_run&, json)> _saver)
		{
			scope_lock lock(host_lock);
			saver = _saver;
		}

		bool has_model_type(const std::string& _model_type)
		{
			scope_lock lock(host_lock);
			return factories.contains(_model_type);
		}

		// creates, starts and registers a run.  Returns nullptr and sets _error on failure.
		std::shared_ptr<model_run> start_run(const std::string& _model_type, json _model, json _run, json _instance,
			const std::string& _run_key, const std::string& _team_name, const std::string& _started_by,
			double _tick_seconds, corona_database* _db, const std::string& _token, std::string& _error,
			bool _resume = false)
		{
			if (shutting_down.load()) {
				_error = "Server is shutting down";
				return nullptr;
			}

			model_instance_factory factory;
			std::function<void(model_run&, json)> run_saver;
			{
				scope_lock lock(host_lock);
				run_saver = saver;
				auto f = factories.find(_model_type);
				if (f == factories.end()) {
					_error = "Unknown model type '" + _model_type + "'";
					return nullptr;
				}
				factory = f->second;
			}

			auto run = std::make_shared<model_run>();
			run->run_key = _run_key;
			run->model_name = _model["model_name"].as_string();
			run->team_name = _team_name;
			run->started_by = _started_by;
			run->tick_seconds = _tick_seconds > 0.001 ? _tick_seconds : 0.05;
			run->instance_class_name = _run["instance_class_name"].as_string();
			run->instance_object_id = _run["instance_object_id"].as_int64_t();
			run->saver = run_saver;

			try {
				run->instance = factory(_model, _run);
				if (not run->instance) {
					_error = "Model type '" + _model_type + "' did not create an instance";
					return nullptr;
				}
				run->instance->context.db = _db;
				run->instance->context.token = _token;
				run->instance->context.user_name = _started_by;
				run->instance->context.team_name = _team_name;
				run->instance->context.run_key = _run_key;
				run->instance->context.instance_class_name = run->instance_class_name;
				run->instance->context.instance_object_id = run->instance_object_id;
				run->begin(_model, _run, _instance, _resume);
			}
			catch (std::exception& exc) {
				_error = std::format("Model failed to start: {0}", exc.what());
				return nullptr;
			}

			{
				scope_lock lock(host_lock);
				runs.insert_or_assign(_run_key, run);
			}
			ensure_scheduler();
			run->wake();
			return run;
		}

		std::shared_ptr<model_run> find_run(const std::string& _run_key)
		{
			scope_lock lock(host_lock);
			auto r = runs.find(_run_key);
			if (r == runs.end())
				return nullptr;
			if (r->second->stopping.load() or r->second->stopped.load())
				return nullptr;
			return r->second;
		}

		// asks the run to stop; its job calls instance->stop() and the scheduler retires it
		bool stop_run(const std::string& _run_key)
		{
			auto run = find_run(_run_key);
			if (not run)
				return false;
			run->stopping = true;
			run->wake();
			return true;
		}

		void shutdown()
		{
			if (shutting_down.exchange(true))
				return;

			std::vector<std::shared_ptr<model_run>> all;
			{
				scope_lock lock(host_lock);
				for (auto& r : runs)
					all.push_back(r.second);
			}
			for (auto& r : all) {
				r->stopping = true;
				r->wake();
			}
			// wait (bounded) for in-flight jobs, so the queue never holds a pointer to a freed run
			for (int i = 0; i < 500; i++) {
				bool busy = false;
				for (auto& r : all) {
					if (r->in_queue.load()) {
						busy = true;
						break;
					}
				}
				if (not busy)
					break;
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
			}
			if (scheduler.joinable())
				scheduler.join();
			scope_lock lock(host_lock);
			runs.clear();
		}
	};

}
