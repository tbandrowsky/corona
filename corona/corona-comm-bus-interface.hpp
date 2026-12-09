#pragma once

/*
CORONA
C++ Low Code Performance Applications for Windows SDK
by Todd Bandrowky
(c) 2024 + All Rights Reserved

MIT License

About this File
interface, in the sense of, junk declared as interfaces to solve foward
declaration problems.  idea was originally to derive both the app and service
buses from the same thing.

Notes

For Future Consideration
*/

#pragma once

namespace corona
{

	class corona_desktop_bus_command;
	class control_base;


	enum class corona_instance
	{
		remote = 0,
		local = 1
	};

	class comm_bus_interface : public system_monitoring_interface
	{
	public:

		virtual corona_client_response create_object(corona_instance _instance, std::string class_name) = 0;
		virtual corona_client_response run_object(corona_instance _instance, json object_information) = 0;
		virtual corona_client_response edit_object(corona_instance _instance, json object_information) = 0;
		virtual corona_client_response put_object(corona_instance _instance, json object_information) = 0;
		virtual corona_client_response get_object(corona_instance _instance, json object_information) = 0;
		virtual corona_client_response delete_object(corona_instance _instance, json object_information) = 0;
		virtual corona_client_response query_objects(corona_instance _instance, json object_information) = 0;
		virtual corona_client_response query(corona_instance _instance, json query_body) = 0;
		virtual corona_client_response copy_object(corona_instance _instance, json query_body) = 0;

		virtual corona_client_response add_item_chest(corona_instance _instance, json add_to_chest_request) = 0;
		virtual corona_client_response remove_item_chest(corona_instance _instance, json remove_from_chest_request) = 0;
		virtual corona_client_response move_item_chest(corona_instance _instance, json move_chest_request) = 0;

		virtual corona_client_response register_user(corona_instance _instance, json _user) = 0;
		virtual corona_client_response confirm_user(corona_instance _instance, std::string _user_name, std::string _confirmation_code) = 0;
		virtual corona_client_response send_user(corona_instance _instance, std::string _user_name) = 0;
		virtual corona_client_response login(corona_instance _instance, std::string _user_name, std::string _password) = 0;
		virtual corona_client_response login(corona_instance _instance) = 0;
		virtual corona_client_response set_password(corona_instance _instance, std::string user_name, std::string validation_code, std::string password1, std::string password2) = 0;
		virtual corona_client_response get_classes(corona_instance _instance) = 0;
		virtual corona_client_response get_class(corona_instance _instance, std::string class_name) = 0;
		virtual corona_client_response put_class(corona_instance _instance, json _class_data) = 0;
		
		virtual void play_audio(audio_function _generator, float _volume = 1.0f, double _duration = -1.0) = 0;

		virtual corona_client_response remote_register_user(json _user) = 0;
		virtual corona_client_response remote_confirm_user(std::string _user_name, std::string _confirmation_code) = 0;
		virtual corona_client_response remote_send_user(std::string _user_name) = 0;
		virtual corona_client_response remote_login(std::string _user_name, std::string _password) = 0;
		virtual corona_client_response remote_login() = 0;
		virtual corona_client_response remote_set_password(std::string user_name, std::string validation_code, std::string password1, std::string password2) = 0;
		virtual corona_client_response remote_get_classes() = 0;
		virtual corona_client_response remote_get_class(std::string class_name) = 0;
		virtual corona_client_response remote_put_class(json _class_data) = 0;
		virtual corona_client_response remote_alter_class(json _class_data) = 0;
		virtual corona_client_response remote_create_object(std::string class_name) = 0;
		virtual corona_client_response remote_run_object(json object_information) = 0;
		virtual corona_client_response remote_edit_object(std::string _class_name, int64_t _object_id, bool _include_children) = 0;
		virtual corona_client_response remote_put_object(json object_information) = 0;
		virtual corona_client_response remote_get_object(std::string _class_name, int64_t _object_id, bool _include_children) = 0;
		virtual corona_client_response remote_delete_object(std::string _class_name, int64_t _object_id) = 0;
		virtual corona_client_response remote_query_objects(json object_information) = 0;
		virtual corona_client_response remote_query(json query_body) = 0;
		virtual corona_client_response remote_add_item_chest(json add_to_chest_request) = 0;
		virtual corona_client_response remote_remove_item_chest(json remove_from_chest_request) = 0;
		virtual corona_client_response remote_move_item_chest(json move_chest_request) = 0;
		virtual corona_client_response remote_copy_object(json move_chest_request) = 0;

		virtual corona_client_response local_register_user(json _user) = 0;
		virtual corona_client_response local_confirm_user(std::string _user_name, std::string _confirmation_code) = 0;
		virtual corona_client_response local_send_user(std::string _user_name) = 0;
		virtual corona_client_response local_login(std::string _user_name, std::string _password) = 0;
		virtual corona_client_response local_login() = 0;
		virtual corona_client_response local_set_password(std::string user_name, std::string validation_code, std::string password1, std::string password2) = 0;
		virtual corona_client_response local_get_classes() = 0;
		virtual corona_client_response local_get_class(std::string class_name) = 0;
		virtual corona_client_response local_put_class(json _class_data) = 0;
		virtual corona_client_response local_alter_class(json _class_data) = 0;	
		virtual corona_client_response local_create_object(std::string class_name) = 0;
		virtual corona_client_response local_run_object(json object_information) = 0;
		virtual corona_client_response local_edit_object(std::string _class_name, int64_t _object_id) = 0;
		virtual corona_client_response local_put_object(json object_information) = 0;
		virtual corona_client_response local_get_object(json object_information) = 0;
		virtual corona_client_response local_delete_object(json object_information) = 0;
		virtual corona_client_response local_query_objects(json object_information) = 0;
		virtual corona_client_response local_query(json query_body) = 0;
		virtual corona_client_response local_copy_object(json query_body) = 0;
		virtual corona_client_response local_add_item_chest(json add_to_chest_request) = 0;
		virtual corona_client_response local_remove_item_chest(json remove_from_chest_request) = 0;
		virtual corona_client_response local_move_item_chest(json move_chest_request) = 0;


	};



    class comm_desktop_bus_interface : public comm_bus_interface
	{

	protected:

		audio_synth_engine	 local_audio_synth;

	public:

		int in_progress = 0;
		time_t command_start = 0;
		time_t command_current = 0;
		time_t elapsed_seconds = 0;

		static comm_desktop_bus_interface* global_bus;
		std::string asset_path;

		comm_desktop_bus_interface()
		{
			if (global_bus == nullptr) {
				global_bus = this;
			}
		}

		virtual ~comm_desktop_bus_interface()
		{
			if (global_bus == this) {
				global_bus = nullptr;
			}
		}

		static comm_desktop_bus_interface* get_service()
		{
			return global_bus;
		}

		template <typename T> T* as()
		{
			return dynamic_cast<T*>(this);
        }

		std::string default_page;

		virtual void run_app_ui(HINSTANCE hInstance, LPSTR command_line, bool fullScreen) = 0;

		virtual bool refresh_ux() = 0;
		virtual HINSTANCE get_instance() = 0;
		virtual std::string get_application_name() = 0;

		virtual void update_focus_list() = 0;

		virtual void error(json _error) = 0;

		virtual void select_page(std::string _path, json_object _obj) = 0;
        virtual void select_control(control_base *_control) = 0;
		virtual void select_frame(int _batch_id, std::string _dest_path, std::string _src_path, json_object _obj, bool _reset_nav = false) = 0;
		virtual void select_frame(int _batch_id, std::string _dest_path, std::string _src_path, json_object _obj, bool _reset_nav, validation_error_collection& _vs) = 0;
        virtual std::shared_ptr<control_base> get_page_controls(std::string _path) = 0;
		virtual void subscribe(control_base* _control) = 0;
		virtual void unsubscribe(control_base* _control) = 0;

		DWORD gui_thread_id = 0;

		bool is_on_ui_thread() {
			DWORD current_thread = ::GetCurrentThreadId();
			// UI threads have message queues
			return current_thread == gui_thread_id;
		}

		virtual void log_error(corona_client_response& ccr, const char* _file = nullptr, int _line = 0)
		{
			log_warning(ccr.message, _file, _line);
		}

		virtual void log_error(json j, const char* _file = nullptr, int _line = 0)
		{
			std::string msg = j["message"].as_string();
			if (msg.empty())
				msg = "Error";
			log_warning(msg, _file, _line);
			log_json<json>(j, 4);
		}

		void run(runnable _runnable)
		{
			general_job* gj = new general_job(_runnable);
			global_job_queue->submit_job(gj);
		}

		void run_ui(runnable _ui_complete)
		{
			runnable temp;
			general_ui_job* guj = new general_ui_job(temp, _ui_complete);
			global_job_queue->submit_job(guj);
		}

		void run_complete(runnable _runnable, runnable _ui_complete)
		{
			general_ui_job* guj = new general_ui_job(_runnable, _ui_complete);
			global_job_queue->submit_job(guj);
		}

		void run_http(runnable_http_request _runnable, runnable_http_response _ui_complete)
		{
			general_http_ui_job* guj = new general_http_ui_job(_runnable, _ui_complete);
			global_job_queue->submit_job(guj);
		}

		template <typename dest, typename item> void run_each(dest* _targets, std::vector<item>& _items, std::function<void(dest* _target, item& _src)> _on_each)
		{
			std::vector<HANDLE> events;

			int counter = 0;
			int bucket_size = _items.size() / (global_job_queue->getThreadCount() + 1);

			if (bucket_size < _items.size())
				bucket_size = _items.size();

			for (int idx = 0; idx < _items.size(); ) {
				HANDLE handle = ::CreateEvent(NULL, FALSE, FALSE, NULL);
				events.push_back(handle);
				int end = idx + bucket_size;
				if (end > _items.size())
					end = _items.size();
				general_job* gj = new general_job([_targets, idx, end, _on_each, &_items]() -> void {
					for (int x = idx; x < end; x++)
					{
						item& itm = _items[x];
						dest* d = &_targets[x];
						_on_each(d, itm);
					}
					}, handle);
				global_job_queue->submit_job(gj);
				idx = end;
			}

			for (auto evt : events) {
				::WaitForSingleObject(evt, INFINITE);
				CloseHandle(evt);
			}
		}

		template <typename item> void run_each(std::vector<item>& _items, std::function<void(item& _item)> _on_each)
		{
			std::vector<HANDLE> events;

			int counter = 0;
			int bucket_size = _items.size() / (global_job_queue->getThreadCount() + 1);

			if (bucket_size < _items.size())
				bucket_size = _items.size();

			for (int idx = 0; idx < _items.size(); ) {
				HANDLE handle = ::CreateEvent(NULL, FALSE, FALSE, NULL);
				events.push_back(handle);
				int end = idx + bucket_size;
				if (end > _items.size())
					end = _items.size();
				std::vector<item>* src_items = &_items;
				general_job* gj = new general_job([idx, end, _on_each, src_items]() -> void {
					for (int x = idx; x < end; x++)
					{
						item& itm = (*src_items)[x];
						_on_each(itm);
					}
					}, handle);
				global_job_queue->submit_job(gj);
				idx = end;
			}

			for (auto evt : events) {
				::WaitForSingleObject(evt, INFINITE);
				CloseHandle(evt);
			}
		}

		template <typename item> void run_each(std::vector<item>& _items, int _width, int _height, std::function<void(int _x, int _y, item& _item)> _on_each)
		{
			std::vector<HANDLE> events;

			int counter = 0;
			int bucket_size = _items.size() / (global_job_queue->getThreadCount() + 1);

			if (bucket_size < _items.size())
				bucket_size = _items.size();

			for (int idx = 0; idx < _items.size(); ) {
				HANDLE handle = ::CreateEvent(NULL, FALSE, FALSE, NULL);
				events.push_back(handle);
				int end = idx + bucket_size;
				if (end > _items.size())
					end = _items.size();
				std::vector<item>* src_items = &_items;
				general_job* gj = new general_job([idx, _width, _height, end, _on_each, src_items]() -> void {
					for (int x = idx; x < end; x++)
					{
						int px = x % _width;
						int py = x / _width;
						item& itm = (*src_items)[x];
						_on_each(px, py, itm);
					}
					}, handle);
				global_job_queue->submit_job(gj);
				idx = end;
			}

			for (auto evt : events) {
				::WaitForSingleObject(evt, INFINITE);
				CloseHandle(evt);
			}
		}

		virtual control_base* create_windows(control_base* _src) = 0;
		virtual control_base* create_control(control_base* _src) = 0;
		virtual control_base* find_control(std::string _name) = 0;

		virtual void object_updated(json_object _data) = 0;
		virtual void object_deleted(json_object _data) = 0;

		virtual json get_form_data(std::string _form_name) = 0;
		virtual json export_form_data(std::string _form_name) = 0;
		virtual void poll(bool _select_default_page) = 0;

		int batch_id = 0;

        virtual int start_batch() { 
			int next_batch = batch_id++;
            batch_data[next_batch] = std::make_shared<json_object>();			 
			if (batch_data.size() > 10) {
				batch_data.erase(batch_data.begin());
			}
			return next_batch;
		}

		virtual void run_command(int _batch_id, std::shared_ptr<corona_desktop_bus_command> _command) = 0;
		virtual void exec_command(int _batch_id, std::shared_ptr<corona_desktop_bus_command> _command) = 0;
		virtual void run_system_command(int _batch_id, std::shared_ptr<corona_desktop_bus_command> _command) = 0;

		virtual void set_properties(json_object _src) = 0;

		// this stuff here is wonky

		virtual void set_variable(int _batch_id, std::string _name, json _value)
		{
			auto it = batch_data.find(_batch_id);
			if (it != std::end(batch_data)) {
                it->second->put_member(_name, _value.value());
			}
		}

		virtual void set_variable(int _batch_id, std::string _name, std::string _value)
		{
			auto it = batch_data.find(_batch_id);
			if (it != std::end(batch_data)) {
				auto temp = std::make_shared<json_string>();
				temp->set_value(_value.c_str());
				it->second->put_member(_name, temp);
			}
		}

		virtual void set_variable(int _batch_id, std::string _name, double _value)
		{
			auto it = batch_data.find(_batch_id);
			if (it != std::end(batch_data)) {
				auto temp = std::make_shared<json_double>();
				temp->value = _value;
				it->second->put_member(_name, temp);
			}
		}

		virtual json get_variable(int _batch_id, std::string _name)
		{
			auto it = batch_data.find(_batch_id);
			if (it != std::end(batch_data)) {
				auto member_it = it->second->at(_name);
				if (member_it) {
					return member_it;
				}
			}
			return json();
		}

		virtual std::string get_variable_str(int _batch_id, std::string _name)
		{
            json t = get_variable(_batch_id, _name);

			if (t.empty()) {
				return "";
			}
			return t.as_string();
		}

		virtual double get_variable_double(int _batch_id, std::string _name)
		{
			json t = get_variable(_batch_id, _name);

			if (t.empty()) {
				return 0.0;
			}
			return t.as_double();
		}

		virtual void play_audio(audio_function _generator, float _volume = 1.0f, double _duration = -1.0)
		{
			local_audio_synth.play(_generator, _volume, _duration);
		}

		virtual corona_client_response local_get_games()
		{
			json_parser jp;
			json filter = jp.create_object();
			filter.put_member_string("class_name", "game");
			auto result = query_objects(corona_instance::local, filter);
			return result;
		}

		virtual corona_client_response local_get_maps()
		{
			json_parser jp;
			json filter = jp.create_object();
			filter.put_member_string("class_name", "map");
			auto result = query_objects(corona_instance::local, filter);
			return result;
		}

		virtual corona_client_response local_create_game(std::string _map_name)
		{
			json_parser jp;
			json filter = jp.create_object();
			filter.put_member_string("class_name", "game");
			auto result = query_objects(corona_instance::local, filter);
			return result;
		}

		virtual corona_client_response local_run_game(object_reference _game)
		{
			json_parser jp;
			json filter = jp.create_object();
			filter.put_member_string("class_name", "game");
			auto result = query_objects(corona_instance::local, filter);
			return result;
		}

		virtual corona_client_response local_stop_game(object_reference _game)
		{
			json_parser jp;
			json filter = jp.create_object();
			filter.put_member_string("class_name", "game");
			auto result = query_objects(corona_instance::local, filter);
			return result;
		}


	protected:
		std::map<int, std::shared_ptr<json_object>> batch_data;
	};

	comm_desktop_bus_interface* comm_desktop_bus_interface::global_bus = nullptr;


	class corona_server_bus_command : public corona_bus_command
	{
	public:

	};

	class corona_desktop_bus_command : public corona_bus_command
	{
	public:
		json data;
		json parameters;

		corona_desktop_bus_command()
		{
			json_parser jp;
			parameters = jp.create_object();
		}

		virtual json execute(int _batch_id, comm_desktop_bus_interface* _bus) = 0;
		virtual json execute_sync(int _batch_id, comm_desktop_bus_interface* _bus) = 0;

		virtual void set_parameter(std::string _name, std::string _value)
		{
			parameters.put_member_string(_name, _value);
		}

		virtual void get_json(json& _dest)
		{}

		virtual void put_json(json& _src)
		{}

		virtual std::string get_name()
		{
			return std::string("command");
		}
	};


}

