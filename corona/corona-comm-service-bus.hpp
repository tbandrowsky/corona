/*
CORONA
C++ Low Code Performance Applications for Windows SDK
by Todd Bandrowky
(c) 2024 + All Rights Reserved

MIT License

About this File
This is the service bus, which coordinates http and the database server.


Notes

For Future Consideration
*/

#pragma once

namespace corona
{

	namespace fs = std::filesystem;


    class service_app_bus : public comm_bus_interface
	{

	public:

		corona_client client; // for remote clients

		std::shared_ptr<corona_database>	local_db;
		std::shared_ptr<application>		app;
		std::shared_ptr<corona_simulation_interface> simulation;

		std::string database_schema_filename;
		int database_threads;

		json_file_watcher database_schema_mon;

		json local_db_config;

        bool database_recreate;

		bool ready_for_polling;

		json system_proof;
		json server_config;

		http_server db_api_server;

		std::string listen_point;
		std::function<void(const std::string& _msg, const char* _file, int _line)> on_logged_error;

		service_app_bus(json _system_config,
			json _server_config,
			std::function<void(const std::string& _msg, const char* _file, int _line)> _on_logged_error,
			bool _is_service = false
		)
		{
            on_logged_error = _on_logged_error;
			system_monitoring_interface::start(); // this will create the global log queue.

            if (system_monitoring_interface::active_mon == nullptr) {
                system_monitoring_interface::active_mon = this;
            }

			init_xtables();

			timer tx;
			date_time t = date_time::now();
			json_parser jp;

			is_service = _is_service;
			local_db_config = _system_config;
			server_config = _server_config;

			log_command_start("comm_service_bus", "startup", t);

			log_information("Country Video Games Corona Database startup");



			ready_for_polling = false;

			database_schema_filename = server_config["schema_filename"].as_string();
			database_threads = server_config["database_threads"].as_int64_t();
			database_recreate = server_config["database_recreate"].as_bool();

			app = std::make_shared<application>(database_threads);
			app->application_name = server_config["application_name"].as_string();

			std::string current_path = fs::current_path().string();
			std::filesystem::path application_path = current_path;
			std::filesystem::path database_path = application_path / app->application_name;
			change_to_folder(database_path.string());

			std::filesystem::path schema_path = database_path;
			schema_path /= database_schema_filename;
			database_schema_mon.filename = schema_path.string();

			listen_point = server_config["listen_point"].as_string();

			if (app->application_name.empty())
			{
				change_to_folder(current_path);
				throw std::logic_error("application_name not specified");
			}

			if (listen_point.empty())
			{
				change_to_folder(current_path);
				throw std::logic_error("listen_point not specified");
			}

			if (database_recreate)
			{
				run("del *.coronatbl");
				run("del *.coronaclass");
				run("del *.coronaindex");
			}

			if (not std::filesystem::exists("classes.coronatbl"))
			{
				try {
					local_db = std::make_shared<corona_database>(database_path.string(), database_path.string());
					corona::game::register_game_models(*local_db);
					local_db->apply_config(_system_config, _server_config);
				}
				catch (std::exception exc)
				{
					log_warning("Could not apply database config", __FILE__, __LINE__);
				}

				json create_database_response = local_db->create_database();

				bool success = create_database_response[success_field].as_bool();
				if (!success) {
					log_json(create_database_response);
					change_to_folder(current_path);
					throw std::exception("Could not create database");
				}

				ready_for_polling = true;
			}
			else
			{

				try {
					local_db = std::make_shared<corona_database>();
					corona::game::register_game_models(*local_db);
					local_db->apply_config(_system_config, _server_config);
					local_db->open_database();
				}
				catch (std::exception exc)
				{
					std::string mxessage = std::format("Could not apply config {}", exc.what());
					log_warning(mxessage, __FILE__, __LINE__);
				}


				ready_for_polling = true;
			}

			bind_web_server(db_api_server);
			db_api_server.start();

			log_information("listening on :" + listen_point, __FILE__, __LINE__);
			for (auto ipath : api_paths) {
				log_information(ipath.path, __FILE__, __LINE__);
			}
			log_command_stop("comm_service_bus", "startup complete", tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			change_to_folder(current_path);
		}

		virtual ~service_app_bus()
		{
			// stop the web
			db_api_server.stop();
			// stop the database.
			// we do this here rather than just letting the pointer release itself 
			// because we want to make sure the database is closed before the job queue is shut down
			if (local_db) {
				local_db = nullptr;
			}
			system_monitoring_interface::active_mon = system_monitoring_interface::global_mon;
		}

        service_app_bus() = delete;
        service_app_bus(const service_app_bus&) = delete;
        service_app_bus& operator=(const service_app_bus&) = delete;
        service_app_bus(service_app_bus&&) = delete;
        service_app_bus& operator=(service_app_bus&&) = delete;

		static service_app_bus* get_service()
		{
			return dynamic_cast<service_app_bus*>(system_monitoring_interface::active_mon);
		}

		void prove_system()
		{
			timer tx;
			date_time t = date_time::now();

			json_parser jp;

			test_master tm;

			log_job_start("verification", "verification start", t, __FILE__, __LINE__);

			std::vector<std::string> dependencies;

			std::shared_ptr<test_set> testo = tm.create_test_set("locks", dependencies);
			test_locks(testo);

			testo = tm.create_test_set("rw locks", dependencies);
			test_rw_locks(testo);

			testo = tm.create_test_set("child_field", dependencies);
			test_parse_child_field(testo);

			// the test is in the old json_data_table stuff that lived up to this data
            // have to pull it back in to keep the logic together. this is important to do
			// and the comment is temporary.
			// 
			// dependencies = { "data block" };
			testo = tm.create_test_set("xrecord", dependencies);
			test_xrecord(testo, app);

			dependencies = { "xrecord" };
			testo = tm.create_test_set("xleaf", dependencies);
			test_xleaf(testo, app);

			dependencies = { "xleaf" };
			testo = tm.create_test_set("xbranch", dependencies);
			test_xbranch(testo, app);

			dependencies = { "xbranch" };
			testo = tm.create_test_set("xtable", dependencies);
			test_xtable(testo, app);

			dependencies = { "xtable" };
			//			dependencies = { "json node", "xtable" };
			testo = tm.create_test_set("master", dependencies);

			bool system_works = tm.prove("master");
			if (not system_works)
			{
				log_job_stop("verification", "verification failed", tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			}
			else
			{
				log_job_stop("verification", "verification complete", tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			}
		}

		std::string system_login()
		{
			json_parser jp;
			std::string sa_user = server_config[sys_user_name_field].as_string();
			std::string sa_password = server_config[sys_user_password_field].as_string();
			json login_request = jp.create_object();
			login_request.put_member(user_name_field, sa_user);
			login_request.put_member(user_password_field, sa_password);
			json login_result = local_db->login_user(login_request);
			bool success = login_result[success_field].as_bool();
			if (not success) {
				log_warning(login_result[message_field].as_string(), __FILE__, __LINE__);
			}
			return login_result[token_field].as_string();
		}

		json get_classes()
		{
			json_parser jp;
			json result;

			std::string token = system_login();

			if (token.empty()) {
				return result;
			}

			json request = jp.create_object();
			request.put_member(token_field, token);

			result = local_db->get_classes(request);

			return result;
		}

		json get_class(std::string _class_name)
		{
			json_parser jp;
			json result;

			std::string token = system_login();

			if (token.empty()) {
				return result;
			}

			json request = jp.create_object();
			request.put_member(token_field, token);
			request.put_member(class_name_field, _class_name);
			result = local_db->get_class(request);

			return result;
		}

		json get_object(std::string _class_name, int64_t _object_id, bool _include_children = false)
		{
			json_parser jp;
			json result;

			std::string token = system_login();

			if (token.empty()) {
				return result;
			}

			json request = jp.create_object();
			request.put_member(token_field, token);
			request.put_member(class_name_field, _class_name);
			request.put_member(include_children_field, _include_children);
			request.put_member_i64(object_id_field, _object_id);
			result = local_db->get_object(request);
			return result;
		}

		json delete_object(std::string _class_name, int64_t _object_id)
		{
			json_parser jp;
			json result;

			std::string token = system_login();

			if (token.empty()) {
				return result;
			}

			json request = jp.create_object();
			request.put_member(token_field, token);
			request.put_member(class_name_field, _class_name);
			request.put_member_i64(object_id_field, _object_id);
			result = local_db->delete_object(request);
			return result;
		}

		json create_object(std::string _class_name)
		{
			json_parser jp;
			json result;

			std::string token = system_login();

			if (token.empty()) {
				return result;
			}

			json request = jp.create_object();
			request.put_member(token_field, token);
			json data = jp.create_object();
			data.put_member(class_name_field, _class_name);
			result = local_db->create_object(request);
			return result;
		}

		json put_object(json _object)
		{
			json_parser jp;
			json result;

			std::string token = system_login();

			if (token.empty()) {
				return result;
			}

			json request = jp.create_object();
			request.put_member(token_field, token);
			request.put_member(data_field, _object);
			result = local_db->put_object(request);

			return result;
		}


		json get_data(std::string _class_name)
		{
			json_parser jp;
			json result;

			std::string token = system_login();

			if (token.empty()) {
				return result;
			}

			json request = R"(
{
	"token":"",
	"from": [
		{ 
			"class_name" : "",
			"name" : "data_source"
		}
	],
	"stages": [
		{
			"name" : "filter_it",
			"class_name" : "filter",
			"input" : "data_source"			
		}
	]
}
)"_jobject;


			request.put_member("token", token);
			json from = request["from"].get_element(0);
			from.put_member(class_name_field, _class_name);
			result = local_db->query(request);

			return result;
		}

		std::function<bool(service_app_bus* _service, json& _command)> command_handler = [this](service_app_bus* _service, json& _command)->bool {
			// this is the default command handler, which does nothing.
			// it can be overridden by the application.
			// 
			// _command is a json object with the command and parameters.
			// 
			// if you want to handle commands, you can do so here.
			// 
			// if you want to handle commands in the application, you can do so by overriding this function.
			// 
			// if you want to handle commands in the service, you can do so by overriding this function.
			// 
			// if you want to handle commands in the database, you can do so by overriding this function.
			// return true if the command can be deleted
			return true;
			};

		void frame_db()
		{
			if (ready_for_polling)
			{
				// get all commands, deleting them as we go.
				// 

				json jcommands = get_data("sys_command");
				if (jcommands.array())
				{
					for (auto jcommand : jcommands)
					{
						command_handler(this, jcommand);
					}
				}
			}
		}

		void poll_db()
		{
			if (ready_for_polling) {
				timer tx;
				json_parser jp;
				json temp;
				date_time start_time = date_time::now();

				bool show_listen = false;

				database_schema_mon.poll(app.get(), [this, start_time, &tx, &show_listen](json& _new_schema) {
					log_command_start("poll_db", "apply schema", start_time, __FILE__, __LINE__);
					auto tempo = local_db->apply_schema(_new_schema);
					log_command_stop("poll_db", "schema applied", tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
					show_listen = true;
					});

				if (show_listen) {
					log_information("Updated server. Listen recap on :" + listen_point, __FILE__, __LINE__);
					for (auto ipath : api_paths) {
						log_information(ipath.path, __FILE__, __LINE__);
					}
				}

				if (false && simulation) {
					json result = get_data("sys_command");
					if (result["success"].as_bool()) {
						json data = result["data"];
						simulation->on_frame(data);
					}
				}
			}
		}


		std::string get_token(http_action_request& _request)
		{
			std::string token;
			std::string bearer = "Bearer ";
			if (_request.authorization.starts_with(bearer.c_str())) {
				token = _request.authorization.substr(bearer.size());
			}
			else
			{
				token = _request.authorization;
			}
			return token;
		}

		json get_banner()
		{
			json_parser jp;
			json body = jp.parse_object(R"(
{
	"Name":"Revolution Service",
	"Version":"1.0"
}
)");

            body.put_member("Name", app->application_name);
			return body;
		}

		json get_openapi()
		{
			json_parser jp;

			json jopenapi = jp.create_object();
			jopenapi.put_member("openapi", std::string("3.0.4"));

			json jinfo = jopenapi.build_member("info");
			jinfo.put_member("title", local_db->default_api_title);
			jinfo.put_member("version", local_db->default_api_version);
			jinfo.put_member("description", local_db->default_api_description);

			json jservers = jp.create_array();

			std::string server_url;
			std::string server_description;

			server_url = listen_point;
			server_description = local_db->default_api_description;

			// now we're building the servers tag.

			json jserver = jp.create_object();
			jserver.put_member("url", server_url);
			jserver.put_member("description", server_description);
			jservers.push_back(jserver);

			auto slistresp = get_data("sys_server");
			auto server_list = slistresp["data"];
			if (server_list.array())
			{
				for (auto server : server_list) {
					server_url = server["server_url"].as_string();
					server_description = server["server_description"].as_string();
					jserver = jp.create_object();
					jserver.put_member("url", server_url);
					jserver.put_member("description", server_description);
					jservers.push_back(jserver);
				}
			}
			jopenapi.put_member("servers", jservers);

			// now we're building the paths tag.

			json jpaths = jopenapi.build_member("paths");

			// Example: /describe endpoint
			for (auto path : api_paths) {
				json jendpoint = jp.create_object();
				json post_op = jp.create_object();
			
				post_op.put_member("summary", std::string("Returns the OpenAPI specification document."));
				post_op.put_member("operationId", std::string("describe"));
				jendpoint.put_member("post", post_op);

				json jpath = jpaths.build_member("/"+path.path);
				json jverb = jpath.build_member(path.verb);

				jverb.put_member("summary", path.description);

				if (path.request_class_name.size() > 0) {
					jverb.build_member("requestBody.content.application/json.schema.$ref", "#/components/schemas/" + path.request_class_name);
                }

				if (path.response_class_name.size() > 0) {
					jverb.build_member("responses.200.content.application/json.schema.$ref", "#/components/schemas/" + path.response_class_name);
				}

				if (path.response_class_name.size() > 0) {
					jverb.build_member("responses.default.content.application/json.schema.$ref", "#/components/schemas/" + path.response_class_name);
				}

			} 

			// and now we're building the schema itself.

			json jschema = local_db->get_openapi_schema("");
			json jschemas = jopenapi.build_member("components.schemas", jschema);

			for (auto path : api_paths) {
				std::string request_class_name = path.request_class_name;
				json jrschema = jp.parse_object(path.request_schema);
				if (jrschema.object() and not jrschema.error()) {
					jschemas.put_member(request_class_name, jrschema);
				}
				else if (jrschema.error() and path.request_schema.size() > 0) {
                    log_error(jrschema, __FILE__, __LINE__);
				}

				std::string response_class_name = path.response_class_name;
				jrschema = jp.parse_object(path.response_schema);
				if (jrschema.object() and not jrschema.error()) {
					jschemas.put_member(response_class_name, jrschema);
				}
				else if (jrschema.error() and path.response_schema.size() > 0) {
					log_error(jrschema, __FILE__, __LINE__);
				}
			}


//			this has way more problems being baked into here than this is possibly worth.
//			just a lot of stuff to control their process and we will need to develop
// 			some proxy capabilities.
// 
//			run_swagger();

			return jopenapi;
		}

		http_handler_function corona_test = [this](http_action_request _request)-> void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
			}
			json fn_response = get_banner();
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_options = [this](http_action_request _request)-> void {
			json_parser jp;
            json fn_response = jp.create_object();
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_login = [this](http_action_request _request)-> void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			auto fn_response = local_db->login_user(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_login_sso = [this](http_action_request _request)-> void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);

				return;

			}
			auto fn_response = local_db->login_user_sso(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};


		http_handler_function corona_classes_get = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			auto fn_response = local_db->get_classes(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};
		http_handler_function corona_class_get = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			auto fn_response = local_db->get_class(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_classes_put = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);

				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			json fn_response = local_db->put_class(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_users_create = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			// there's not a token in create_user to allow anyone to onboard.
			json fn_response = local_db->create_user(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_users_send_confirm = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			json fn_response = local_db->user_send_code(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_users_confirm = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			json fn_response = local_db->user_confirm_code(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};


		http_handler_function corona_user_password = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			json fn_response = local_db->set_user_password(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_user_home = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			local_db->scrub_object(parsed_request);
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			json fn_response = local_db->user_home(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_user_set_team = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->user_set_team(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_team_invite = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->team_invite(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_team_accept = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->team_accept(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_team_leave = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->team_leave(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_team_remove_member = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->team_remove_member(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_team_members = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->team_members(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_user_zennies = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->user_zennies(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_zenny_packages = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->zenny_packages(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_zenny_buy = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->zenny_buy(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_zenny_purchase_status = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->zenny_purchase_status(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		// PayPal webhook: no user token.  Passes the parsed event and the PayPal-* headers to the engine.
		http_handler_function corona_paypal_webhook = [this](http_action_request _request)->void {
			json_parser jp;
			json parsed_event = parse_request(_request.request);
			if (parsed_event.error() or not parsed_event.object()) {
				_request.send_response(400, "Bad request", jp.create_object());
				return;
			}
			json headers = jp.create_object();
			std::istringstream lines(_request.request.headers);
			std::string line;
			while (std::getline(lines, line)) {
				if (not line.empty() and line.back() == '\r')
					line.pop_back();
				auto colon = line.find(':');
				if (colon == std::string::npos)
					continue;
				std::string name = line.substr(0, colon);
				std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return (char)std::tolower(c); });
				if (not name.starts_with("paypal-"))
					continue;
				std::string value = line.substr(colon + 1);
				while (not value.empty() and value.front() == ' ')
					value.erase(0, 1);
				headers.put_member(name, value);
			}
			json request = jp.create_object();
			request.put_member("event", parsed_event);
			request.put_member("headers", headers);
			json fn_response = local_db->paypal_webhook(request);
			bool retry = fn_response["retry"].as_bool();
			bool ok = fn_response[success_field].as_bool();
			if (retry)
				_request.send_response(503, "Retry", fn_response);
			else if (not ok)
				_request.send_response(400, "Rejected", fn_response);
			else
				_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_start_model = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->start_model(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_stop_model = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->stop_model(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_send_message = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->send_message(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_resume_model = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->resume_model(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_objects_get = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->get_object(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_objects_copy = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->copy_object(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_describe = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			json fn_response = get_openapi();
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};


		http_handler_function corona_objects_query = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			//local_db->scrub_object(parsed_request);

			json fn_response = local_db->query(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_objects_create = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->create_object(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_objects_put = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->put_object(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_objects_delete = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			local_db->scrub_object(parsed_request);
			json fn_response = local_db->delete_object(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_objects_edit = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;

			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
//			local_db->scrub_object(parsed_request);
			json fn_response = local_db->edit_object(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_objects_run = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
//			local_db->scrub_object(parsed_request);
			json fn_response = local_db->run_object(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_objects_run_method = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			//			local_db->scrub_object(parsed_request);
			json fn_response = local_db->run_method(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};


		http_handler_function corona_chest_add = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			//			local_db->scrub_object(parsed_request);
			json fn_response = local_db->run_object(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_chest_remove = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			//			local_db->scrub_object(parsed_request);
			json fn_response = local_db->run_object(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		http_handler_function corona_chest_move = [this](http_action_request _request)->void {
			json parsed_request = parse_request(_request.request);
			if (parsed_request.error()) {
				http_response error_response = create_response(500, parsed_request);
				_request.send_response(500, "Parse error", parsed_request);
				return;
			}
			std::string token = get_token(_request);
			parsed_request.put_member(token_field, token);
			//			local_db->scrub_object(parsed_request);
			json fn_response = local_db->run_object(parsed_request);
			http_response response = create_response(200, fn_response);
			_request.send_response(200, "Ok", fn_response);
			};

		json parse_request(http_request _request)
		{
			json_parser jph;
			json request;

			try {

				if (_request.body.get_size() > 1)
				{
					request = jph.parse_object(_request.body.get_ptr());
				}
				else
				{
					request = jph.create_object();
				}

			}
			catch (std::exception exc)
			{
                std::string mxessage = std::format("Could not parse request body: {}", exc.what());
                system_monitoring_interface::active_mon->log_warning(mxessage, __FILE__, __LINE__);
			}

			return request;
		}

		http_response check_parse_error(json _request)
		{ 
			http_response response;

			response.content_type = "application/json";
			response.http_status_code = 200;

			if (_request.is_member("ClassName", parse_error_class)) {
				response.http_status_code = 504;
				response.response_body = _request.to_buffer();
				response.content_length = response.response_body.get_size();
				return response;
			}

			return response;
		}

		http_response create_response(int _http_status_code, json _source)
		{
			http_response response;

			response.http_status_code = _http_status_code;
			response.content_type = "application/json";
			response.response_body = _source.to_buffer();
			response.content_length = response.response_body.get_size();
			response.server = app->application_name;
			response.system_result = os_result(0);
			response.headers["Allow"]="POST";
			response.headers["Access-Control-Allow-Origin"] = "*";
			return response;
		}

		class api_definition
		{
		public:
			std::string path;
			std::string name;
			std::string description;
			std::string verb;
			std::string request_class_name;
			std::string response_class_name;
			std::string request_schema;
			std::string response_schema;

			api_definition() = default;
			api_definition(const api_definition& _src) = default;
			api_definition(api_definition&& _src) = default;
			api_definition &operator =(const api_definition& _src) = default;
			api_definition &operator =(api_definition&& _src) = default;
			~api_definition() = default;
		};

		std::string run(const std::string& _command)
		{
			char buffer[4096] = {};
			std::string result;

#if defined(_WIN32)
			std::unique_ptr<FILE, decltype(&_pclose)> pipe(_popen(_command.c_str(), "r"), _pclose);
#else
			std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(commandLine.c_str(), "r"), pclose);
#endif

			if (!pipe) {
				throw std::runtime_error("Failed to run command: " + _command);
			}

			while (std::fgets(buffer, sizeof(buffer)-10, pipe.get()) != nullptr) {
				result += buffer;
			}
			return result;
		}

		bool DoesUrlReservationExist(const std::string& url) 
		{
			// Command to check URL reservations
			std::string command = "netsh http show urlacl";
			std::string result = run(command);
			return result.find(url) != std::string::npos;
		}

		std::vector<api_definition> api_paths;

		void bind_web_server(http_server& _server)
		{
			std::string root_path = listen_point;
			std::string base_path;

			try {

				if (app->is_admin())
				{
                    log_warning("Running as admin", __FILE__, __LINE__);
					if (!DoesUrlReservationExist(root_path)) {
						log_warning("Url reservation not found.", __FILE__, __LINE__);
						std::string net_acl_command = std::format("netsh http add urlacl url = {} user = \\Everyone", root_path);
						std::string result = run(net_acl_command);
						std::cout << result << std::endl;
					}
				}

				base_path = root_path;

				if (root_path.starts_with("http://")) {
					base_path = base_path.substr(7);
				}
				else if (root_path.starts_with("https://")) {
					base_path = base_path.substr(8);
				}

				int idx = base_path.find('/');

				if (idx != std::string::npos) {
					base_path = base_path.substr(idx+1);
				}

				if (not base_path.ends_with('/')) {
					base_path += "/";
				}

				if (not root_path.ends_with('/')) {
					root_path += "/";
				}

				api_paths.clear();

                api_definition new_api;

				/**************
				Bind test
				***************/
				new_api.name = "test";
				new_api.description = "Returns test handler for this server.";
				new_api.path = "test/";
				new_api.verb = "get";
				new_api.request_schema = {};
				new_api.response_schema = {};
				new_api.request_class_name = {};
				new_api.response_class_name = {};
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbGET, root_path, base_path, new_api.path, corona_test);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);

/**************
Bind home
***************/
				new_api.path = "home/";
				new_api.name = "home";
				new_api.description = "Accepts a request containing a token and returns user home.";
				new_api.verb = "post";
				new_api.request_schema = {};
				new_api.response_schema = {};
				new_api.request_class_name = {};
				new_api.response_class_name = {};
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_user_home);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);

                /**************
				* Create user
				*/
				new_api.request_class_name = "sys_create_user_request";
				new_api.response_class_name = "sys_create_user_response";

				new_api.request_schema = R"({
  "type": "object",
  "properties": {
	"token": {
	  "type": "string",
	  "description": "Passed in via the auth header, it is noted that the token contains the user name, and we use that."
	},
	"user_name": {
	  "type": "string",
	  "description": "The user name of the new user."
	}
  }
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the user was created successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object",
	  "description": "Result object or objects."
	},
  }
})";



/**************
Bind createuser
***************/
				new_api.name = "create_user";
				new_api.description = "Creates a user, sending, if possible, a sign on email for the new user.  The proposed user name will be adjusted to a new user name.  Can be used by users signing themselves up.";
				new_api.path = "login/createuser/";
				new_api.verb = "post";
				new_api.request_class_name = "sys_create_user_request";
				new_api.response_class_name = "sys_create_user_response";

				new_api.request_schema = R"({
  "type": "object",
  "properties": {
	"user_name": {
	  "type": "string",
	  "description": "The user name of the new user."
	},
	"email": {
	  "type": "string",
	  "description": "The user name of the new user.",
	  "format": "email"
	},
	"password1": {
	  "type": "string",
	  "description": "Password 1.",
	  "format": "password"
	},
	"password2": {
	  "type": "string",
	  "description": "Password 2.",
	  "format": "password"
	}
  }
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the user was created successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object",
	  "description": "Result object or objects."
	},
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_users_create);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);

/**************
Bind loginuser
***************/

				new_api.path = "login/loginuser/";
				new_api.verb = "post";
				new_api.name = "login_user";
				new_api.description = "Attempt to access the system.";
				new_api.request_schema = R"({
  "type": "object",
  "properties": {
	"user_name": {
	  "type": "string",
	  "description": "The user name of the new user."
	},
	"password": {
	  "type": "string",
	  "description": "Password",
	  "format": "password"
	}
  }
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the user was obtained successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object",
	  "description": "Result object or objects."
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				new_api.request_class_name = "sys_login_user_request";
				new_api.response_class_name = "sys_login_user_response";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_login);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);

/**************
Bind loginusersso
***************/

				new_api.path = "login/loginusersso/";
				new_api.verb = "post";
				new_api.name = "login_user";
				new_api.description = "Attempt to access the system.";
				new_api.request_schema = R"({
  "type": "object",
  "properties": {
	"user_name": {
	  "type": "string",
	  "description": "The user name of the new user."
	},
	"email": {
	  "type": "string",
	  "description": "The user name of the new user.",
	  "format": "email"
	},
    "sso_token": {
	  "type": "string",
	  "description": "SSO Token from identity provider."
	},
	"provider": {
	  "type": "string",
	  "description": "Identity provider."
	}
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the user was obtained successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object",
	  "description": "Result object or objects."
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				new_api.request_class_name = "sys_login_user_request";
				new_api.response_class_name = "sys_login_user_response";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_login_sso);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);

/**************
Bind confirmuser
***************/
				new_api.path = "login/confirmuser/";
				new_api.verb = "post";
				new_api.name = "confirm_user";
				new_api.description = "Validate a code sent previously to a user's email.";
				new_api.request_class_name = "sys_confirm_user_request";
				new_api.response_class_name = "sys_confirm_user_response";
				new_api.request_schema = R"({
  "type": "object",
  "properties": {
	"user_name": {
	  "type": "string",
	  "description": "Your user name."
	},
	"validation_code": {
	  "type": "string",
	  "description": "The code you received via email."
	}
  }
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the user was created successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object",
	  "description": "Result object or objects."
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_users_confirm);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);

/**************
Bind SENDUSER
***************/

				new_api.path = "login/senduser/";
				new_api.verb = "post";
				new_api.name = "send_user";
				new_api.description = "Send a secret code to a user's email so they can login again or confirm a password change.";
				new_api.request_class_name = "sys_sendcode_user_request";
				new_api.response_class_name = "sys_sendcode_user_response";
				new_api.request_schema = R"({
  "type": "object",
  "properties": {
	"user_name": {
	  "type": "string",
	  "description": "Your user name."
	}
  }
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if sent successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object",
	  "description": "Result object or objects."
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";


				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_users_send_confirm);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);



/**************
Bind passworduser
***************/

				new_api.path = "login/passworduser/";
				new_api.verb = "post";
				new_api.name = "change_password";
				new_api.description = "Changes a user's password.";
				new_api.request_class_name = "sys_sendcode_user_request";
				new_api.response_class_name = "sys_sendcode_user_response";
				new_api.request_schema = R"({
  "type": "object",
  "required": [ "user_name", "password1", "password2" ],
  "properties": {
	"user_name": {
	  "type": "string",
	  "description": "Your user name."
	},
	"password1": {
	  "type": "string",
	  "description": "Code you received in email.",
	  "format": "password"
	},
	"password2": {
	  "type": "string",
	  "description": "Code you received in email.",
	  "format": "password"
	},
	"validation_code": {
	  "type": "string",
	  "description": "Code you received in email."
	}
  }
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if changed successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object",
	  "description": "Result object or objects."
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_user_password);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);

/**************
Bind select team
***************/

				new_api.path = "user/set_team/";
				new_api.verb = "post";
				new_api.name = "set_team";
				new_api.description = "Allows a user to switch their team.";
				new_api.request_class_name = "sys_set_team_request";
				new_api.response_class_name = "sys_set_team_response";
				new_api.request_schema = R"({
  "type": "object"
  "properties": {
	"team_name": {
	  "type": "string",
	  "description": "Selects new team if you are permitted to do so."
	}
  }
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True, so data should have results in it."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "array",
	  "description": "Result object or objects."
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_user_set_team);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);

/**************
Bind team invitations and membership
***************/

				{
					const char* team_response_schema = R"({
  "type": "object",
  "properties": {
	"success": { "type": "boolean", "description": "True if the call worked." },
	"message": { "type": "string", "description": "Text of message." },
	"data": { "type": "object", "description": "Result." },
	"token": { "type": "string", "description": "Token for the user to use in subsequent requests." }
  }
})";
					struct team_api_binding {
						const char* path;
						const char* name;
						const char* description;
						const char* request_schema;
						http_handler_function* handler;
					};
					team_api_binding team_bindings[] = {
						{ "team/invite/", "team_invite", "Team owner invites an e-mail address to the team. An invitation code is e-mailed.",
						  R"({ "type": "object", "properties": { "team_name": { "type": "string" }, "email": { "type": "string" } } })", &corona_team_invite },
						{ "team/accept/", "team_accept", "Signed in user accepts an invitation sent to their e-mail address.",
						  R"({ "type": "object", "properties": { "team_name": { "type": "string" }, "code": { "type": "string" } } })", &corona_team_accept },
						{ "team/leave/", "team_leave", "Signed in user leaves a team they were invited to.",
						  R"({ "type": "object", "properties": { "team_name": { "type": "string" } } })", &corona_team_leave },
						{ "team/remove_member/", "team_remove_member", "Team owner removes a member.",
						  R"({ "type": "object", "properties": { "team_name": { "type": "string" }, "member_user_name": { "type": "string" } } })", &corona_team_remove_member },
						{ "team/members/", "team_members", "Lists team members. The owner also sees pending invitations.",
						  R"({ "type": "object", "properties": { "team_name": { "type": "string" } } })", &corona_team_members },
						{ "user/zennies/", "user_zennies", "The signed in user's zenny balance and recent transactions, newest first.",
						  R"({ "type": "object", "properties": { "limit": { "type": "integer" } } })", &corona_user_zennies },
						{ "zenny/packages/", "zenny_packages", "Zenny packages that can be bought.",
						  R"({ "type": "object" })", &corona_zenny_packages },
						{ "zenny/buy/", "zenny_buy", "Starts a PayPal purchase of a zenny package. Open approve_url in a browser, then poll zenny/purchase_status/.",
						  R"({ "type": "object", "properties": { "package_id": { "type": "string" } } })", &corona_zenny_buy },
						{ "zenny/purchase_status/", "zenny_purchase_status", "Status of a purchase. Checks with PayPal and credits zennies once payment completes.",
						  R"({ "type": "object", "properties": { "purchase_key": { "type": "string" } } })", &corona_zenny_purchase_status },
						{ "model/start/", "start_model", "Starts a run of a model for the caller's current team. Spends the model's start_cost in zennies.",
						  R"({ "type": "object", "properties": { "model_name": { "type": "string" }, "run_name": { "type": "string" }, "run_description": { "type": "string" } } })", &corona_start_model },
						{ "model/stop/", "stop_model", "Stops a run. Allowed for the player who started it, the team owner, or the system user.",
						  R"({ "type": "object", "properties": { "run_key": { "type": "string" } } })", &corona_stop_model },
						{ "model/resume/", "resume_model", "Reopens a rental the server cut off, for the renting user, at no charge, from its last save. If it is still running, refreshes its token.",
						  R"({ "type": "object", "properties": { "run_key": { "type": "string" } } })", &corona_resume_model },
						{ "model/send_message/", "send_message", "Sends input to a run from one input device (keyboard, gamepad0..gamepad3). With no message, returns the run's state.",
						  R"({ "type": "object", "properties": { "run_key": { "type": "string" }, "input_device": { "type": "string" }, "message": { "type": "object" }, "messages": { "type": "array" } } })", &corona_send_message },
						{ "paypal/webhook/", "paypal_webhook", "PayPal webhook receiver. Register this url in the PayPal developer dashboard.",
						  R"({ "type": "object" })", &corona_paypal_webhook },
					};
					for (auto& tb : team_bindings) {
						new_api.path = tb.path;
						new_api.verb = "post";
						new_api.name = tb.name;
						new_api.description = tb.description;
						new_api.request_class_name = std::string("sys_") + tb.name + "_request";
						new_api.response_class_name = std::string("sys_") + tb.name + "_response";
						new_api.request_schema = tb.request_schema;
						new_api.response_schema = team_response_schema;
						api_paths.push_back(new_api);
						_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, *tb.handler);
						_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);
					}
				}

/**************
Bind get classes
***************/

				new_api.path = "classes/get/";
				new_api.verb = "post";
				new_api.name = "get_classes";
				new_api.description = "Retrieves all the classes on the server that the user can access.";
				new_api.request_class_name = "sys_get_classes_request";
				new_api.response_class_name = "sys_get_classes_response";
				new_api.request_schema = R"({
  "type": "object"
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True, so data should have results in it."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "array",
	  "description": "Result object or objects."
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_classes_get);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);


				/**************
				Bind get class details
				***************/

				new_api.path = "classes/get/details/";
				new_api.verb = "post";
				new_api.name = "get_class_details";
				new_api.description = "Retrieves details of classes on the server that the user can access.  This class provides a physical map over and above what just get_classes does, but the map really, isn't something you'll need that much.";
				new_api.request_class_name = "sys_get_class_details";
				new_api.response_class_name = "sys_get_class_response";
				new_api.request_schema = R"({
  "type": "object"

})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "true if successful."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object",
	  "description": "Result object or objects."
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_class_get);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);


				/**************
				Bind put_class 
				***************/

				new_api.path = "classes/put/";
				new_api.verb = "post";
				new_api.name = "put_class_details";
				new_api.description = "Updates a class definition and its data.  If a base class has new fields, they are added to the descedendants as well.";
				new_api.request_class_name = "sys_put_class_request";
				new_api.response_class_name = "sys_put_class_response";
				new_api.request_schema = R"({
  "type": "object",
  "properties": {
		"data": {
		  "type": "object",
		  "description": "The class definition to update."
		}
  }
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the class was updated successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object",
	  "description": "Result class."
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_classes_put);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);


				/**************
				Bind get_object
				***************/

				new_api.path = "objects/get/";
				new_api.verb = "post";
				new_api.name = "get_object";
				new_api.description = "Fetches an object by class_name and object_id.";
				new_api.request_class_name = "sys_get_object_request";
				new_api.response_class_name = "sys_get_object_response";
				new_api.request_schema = R"({
  "type": "object",
  "properties": {
		"class_name": {
		  "type": "string",
		  "description": "The class of the object to get."
		},
		"object_id": {
		  "type": "integer",
		  "description": "The id of the object to get."
		}
  }
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the user was created successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object",
	  "description": "Result object or objects."
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_objects_get);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);




				/**************
				Bind query objects
				***************/

				new_api.path = "objects/query/";
				new_api.verb = "post";
				new_api.name = "query_objects";
				new_api.description = "Returns a stream of objects based on a query composed of where, joins, and project.";
				new_api.request_class_name = "sys_query_request";
				new_api.response_class_name = "sys_query_response";
				new_api.request_schema = R"({
  "type": "object",
  "properties": {
		"from": {
		  "type": "array",
		  "description": "classes that contain data."
		},
		"stages": {
		  "type": "array",
		  "description": "stages such as filter, joined_by, project."
		}
  }
})";

				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the query was successful."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "array",
	  "description": "Result objects.",
	  "items": {
			"type":"object"
	  }
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_objects_query);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);
				api_paths.push_back(new_api);

				/**************
				Bind create object
				***************/


				new_api.path = "objects/create/";
				new_api.verb = "post";
				new_api.name = "create_objects";
				new_api.description = "Constructs a new object of a given class.";
				new_api.request_class_name = "sys_create_request";
				new_api.response_class_name = "sys_create_response";
				new_api.request_schema = R"({
  "type": "object",
  "properties": {
		"data": {
		  "type": "object",
		  "description": "contains .",
		  "properties" : {
			"class_name" : {
				"type" : "string"
			}
		  }
		}
	}
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the object was created successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
		  "type": "object",
		  "description": "object that was created."		  
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_objects_create);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);


				/**************
				Bind put object
				***************/

				new_api.path = "objects/put/";
				new_api.verb = "post";
				new_api.name = "put_objects";
				new_api.description = "Updates one or more objects, validating each.";
				new_api.request_class_name = "sys_put_object_request";
				new_api.response_class_name = "sys_put_object_response";
				new_api.request_schema = R"({
  "type": "object",
  "data": {
		"type": "array",
		"description": "classes that contain data."
	}
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the object was saved successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object"
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_objects_put);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);


				/**************
				Bind delete object
				***************/

				new_api.path = "objects/delete/";
				new_api.verb = "post";
				new_api.name = "delete_object";
				new_api.description = "Delete an object by class name and id.";
				new_api.request_class_name = "sys_delete_object_request";
				new_api.response_class_name = "sys_delete_object_response";
				new_api.request_schema = R"({
  "type": "object",
	"properties": {
	  "class_name": {
			"type": "string",
			"description": "class of object to delete."
		},
	  "object_id": {
			"type": "number",
			"description": "id of object to delete."
		}
	}
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the object was deleted successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object"
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_objects_delete);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);


				/**************
				Bind edit 
				***************/

				new_api.path = "objects/edit/";
				new_api.verb = "post";
				new_api.name = "get_object";
				new_api.description = "Fetches an object by class_name and object_id, also returning its schema and edit options.";
				new_api.request_class_name = "sys_edit_object_request";
				new_api.response_class_name = "sys_edit_object_response";
				new_api.request_schema = R"({
  "type": "object",
	"properties": {
	  "class_name": {
			"type": "string",
			"description": "class of object to edit."
		},
	  "object_id": {
			"type": "number",
			"description": "id of object to edit."
		},
	  "include_children": {
			"type": "boolean",
			"description": "If true, include children of the object."
		}
	}
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the object was deleted successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object"
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				new_api.request_class_name = "sys_edit_object_request";
				new_api.response_class_name = "sys_edit_object_response";
				new_api.verb = "post";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_objects_edit);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);


				/**************
				Bind run
				***************/

				new_api.path = "objects/run/";
				new_api.verb = "post";
				new_api.name = "run_object";
				new_api.description = "Puts an object, validating and updating it.  Then, runs any query methods on the object, returning the resultant object.";
				new_api.request_class_name = R"(sys_run_object_request)";
				new_api.response_class_name = R"(sys_run_object_response)";
				new_api.request_schema = R"({
  "type": "object",
  "data": {
		"type": "object",
		"description": "object to run."
	},
   "include_children": "boolean"
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the object was deleted successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object"
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_objects_run);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);


				/**************
				Bind run_method
				***************/

				new_api.path = "objects/run_method/";
				new_api.verb = "post";
				new_api.name = "run_method";
				new_api.description = "Runs a method on an object and returns the method results.";
				new_api.request_class_name = R"(sys_run_method_request)";
				new_api.response_class_name = R"(sys_run_method_response)";
				new_api.request_schema = R"({
  "type": "object",
  "data": {
		"class_name": "class of object",
		"object_id": "id of object."
	}
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the object was deleted successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "array"
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_objects_run);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);



				new_api.path = "objects/copy/";
				new_api.name = "copy_object";
				new_api.verb = "post";
				new_api.description = "Creates a copy of an object.  This actually can cast an object to something else as well.";
				new_api.request_class_name = R"(sys_copy_object_request)";
				new_api.response_class_name = R"(sys_copy_object_response)";
				new_api.request_schema = R"({
  "type": "object",
	"properties": {
	  "from": {
			"type": "object",
			"properties": {
				"class_name": {
					"type": "string",
					"description": "class of object to copy."
				},
				"object_id": {
					"type": "number",
					"description": "id of object to copy."
				},
				"path": {
					"type": "string",
					"description": "member of object to copy."
				}
			}
		},
		"to": {
			"type": "object",
			"properties": {
				"class_name": {
					"type": "string",
					"description": "class of draw_rectangle."
				},
				"object_id": {
					"type": "number",
					"description": "id of draw_rectangle."
				},
				"path": {
					"type": "string",
					"description": "member of object to copy."
				}
			}
		},
		"transform": {
			"type": "object",
			"properties": {
				"class_name": {
					"type": "string",
					"description": "Class to transform to.  Basically, do a memberwise copy of the source class into this one, matching fields updated."
				}
			}
		}
	}
})";
				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the object was deleted successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object"
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_objects_copy);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);


				new_api.path = "chest/add/";
				new_api.name = "add_to_chest";
				new_api.verb = "post";
				new_api.description = "Adds an object to the chest.";
				new_api.request_class_name = R"(sys_add_to_chest_request)";
				new_api.response_class_name = R"(sys_add_to_chest_response)";
				new_api.request_schema = R"({
  "type": "object",
	"properties": {
		"class_name": {
			"type": "string",
			"description": "class of object to copy."
		},
		"object_id": {
			"type": "number",
			"description": "id of object to copy."
		},
		"chest_name": {
			"type": "string",
			"description": "member of object to copy."
		},
		"item_data": {
			"type": "object",
			"description": "data about the item to add. item_data can be an array.",
			"properties": {
				"part_class": {
					"type": "number",
					"description": "quantity to add."
				}
				"part_id": {
					"type": "number",
					"description": "object id of part."
				}
				"quantity": {
					"type": "number",
					"description": "quantity to add."
				}
			}
	}
})";

				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the object was deleted successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object"
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_chest_add);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);


				new_api.path = "chest/remove/";
				new_api.name = "remove_from_chest";
				new_api.verb = "post";
				new_api.description = "Removes an object from the chest.";
				new_api.request_class_name = R"(sys_remove_from_chest_request)";
				new_api.response_class_name = R"(sys_remove_from_chest_response)";
				new_api.request_schema = R"({
  "type": "object",
	"properties": {
		"class_name": {
			"type": "string",
			"description": "class of object to copy."
		},
		"object_id": {
			"type": "number",
			"description": "id of object to copy."
		},
		"chest_name": {
			"type": "string",
			"description": "member of object to copy."
		},
		"item_data": {
			"type": "object",
			"description": "data about the item to remove. item_data can be an array.",
			"properties": {
				"part_class": {
					"type": "number",
					"description": "quantity to add."
				}
				"part_id": {
					"type": "number",
					"description": "object id of part."
				}
				"quantity": {
					"type": "number",
					"description": "quantity to remove."
				}
			}
	}
})";

				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the object was deleted successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object"
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_chest_remove);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);

				new_api.path = "chest/move/";
				new_api.name = "remove_from_chest";
				new_api.verb = "post";
				new_api.description = "Moves items from one chest to another.";
				new_api.request_class_name = R"(sys_remove_from_chest_request)";
				new_api.response_class_name = R"(sys_remove_from_chest_response)";
				new_api.request_schema = R"({
  "type": "object",
	"properties": {
		"from": {
			"type": "object",
			"properties": {
				"object_id": {
					"type": "number",
					"description": "id of object to copy."
				},
				"chest_name": {
					"type": "string",
					"description": "member of object to copy."
				}
			}
		},
		"to": {
			"type": "object",
			"properties": {
				"object_id": {
					"type": "number",
					"description": "id of object to copy."
				},
				"chest_name": {
					"type": "string",
					"description": "class of object to copy."
				}
			}
		},		
		"item_data": {
			"type": "object",
			"description": "data about the item to remove. item_data can be an array.",
			"properties": {
				"part_class": {
					"type": "number",
					"description": "quantity to add."
				}
				"part_id": {
					"type": "number",
					"description": "object id of part."
				}
				"quantity": {
					"type": "number",
					"description": "quantity to remove."
				}
			}
	}
})";

				new_api.response_schema = R"({
  "type": "object",
  "properties": {
	"success": {
	  "type": "boolean",
	  "description": "True if the object was deleted successfully."
	},
	"message": {
	  "type": "string",
	  "description": "Text of message."
	},
	"data": {
	  "type": "object"
	},
	"token": {
	  "type": "string",
	  "description": "Token for the user to use in subsequent requests."
	}
  }
})";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbPOST, root_path, base_path, new_api.path, corona_chest_move);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);

				new_api.path = "describe/";
				new_api.verb = "get";
				new_api.name = "describe";
				new_api.description = "Returns this open api specification.";
				new_api.request_schema = {};
				new_api.response_schema = {};
				new_api.request_class_name = R"()";
				new_api.response_class_name = R"()";
				api_paths.push_back(new_api);
				_server.put_handler(HTTP_VERB::HttpVerbGET, root_path, base_path, new_api.path, corona_describe);
				_server.put_handler(HTTP_VERB::HttpVerbOPTIONS, root_path, base_path, new_api.path, corona_options);
			}
			catch (std::exception exc)
			{
				log_exception(exc, __FILE__, __LINE__);
			}

		}

		virtual void log_exception(std::exception exc, const char* _file = nullptr, int _line = 0) override
		{
			std::string msg = std::format("Exception:{0}",  exc.what());
			if (msg.empty())
				msg = "Warning";
			system_monitoring_interface::log_warning(msg, _file, _line);
			if (on_logged_error) {
				on_logged_error(msg, _file, _line);
			}
		}

		virtual void log_warning(std::string _message, const char* _file = nullptr, int _line = 0) override
		{
			std::string msg = _message;
			if (msg.empty())
				msg = "Warning";
            system_monitoring_interface::log_warning(msg, _file, _line);
			if (on_logged_error) {
				on_logged_error(msg, _file, _line);
			}
        }

		virtual void log_error(json j, const char* _file = nullptr, int _line = 0)
		{
			std::string msg = j["message"].as_string();
			if (msg.empty())
				msg = "Error";
			log_warning(msg, _file, _line);
			log_json<json>(j, 4);
			if (on_logged_error) {
				std::string temp = j.to_json();
				msg = msg + "\nThe JSON is:\n" + temp;
				on_logged_error(msg, _file, _line);
			}
		}

		double frame_seconds = 1.0 / 20.0; // 60 frames per second	
		double poll_seconds = 12.0;

		std::chrono::steady_clock::time_point last_frame_time = std::chrono::high_resolution_clock::now();
		std::chrono::steady_clock::time_point last_poll_time = std::chrono::high_resolution_clock::now();

		int64_t total_frames = 0;
		int64_t missed_frames = 0;

		void run_frame()
		{
			::Sleep(1);

			auto current_frame_time = std::chrono::high_resolution_clock::now();
			const std::chrono::duration<double> diff_frame = current_frame_time - last_frame_time;
            double elapsed_frames = diff_frame.count() / frame_seconds;
			int64_t efc = elapsed_frames;

			if (efc > 0) {
				total_frames += efc;
                missed_frames += efc - 1;
				last_frame_time = current_frame_time;
			}

			const std::chrono::duration<double> diff_poll = current_frame_time - last_poll_time;

			double elapsed_polls = diff_poll.count() / poll_seconds;
			int64_t efp = elapsed_polls;
			if (efp > 0) {
                poll_db();
                last_poll_time = current_frame_time;
            }
		}

		HANDLE swagger_process = nullptr;
		lockable swagger_lock;

		void run_swagger()
		{
			scope_lock lock_me(swagger_lock);

			std::string system_command;
			std::string describe_url = listen_point + "/describe";

			if (swagger_process != nullptr) 
			{
				// check to see if we are busy.  if so, then, cool, but if not, then, we need to close the handle and create another 
				// process.
				int msg = ::WaitForSingleObject(swagger_process, 50);

				if (msg == WAIT_OBJECT_0) {
					CloseHandle(swagger_process);
					swagger_process = nullptr;
				}
			}

			if (swagger_process == nullptr)
			{
                swagger_process = ::CreateEvent(NULL, FALSE, FALSE, NULL);
				system_command = R"(docker run -p 6677:8080 -e SWAGGER_JSON_URL=)";
				system_command += describe_url;
				system_command += R"( -e BASE_URL=/api -e SWAGGER_ALLOW_ORIGIN=* swaggerapi/swagger-ui)";
				system_job* sj = new system_job(system_command, swagger_process);
				global_job_queue->submit_job(sj);
			}
		}

		void run(runnable _runnable)
		{
			general_job* gj = new general_job(_runnable);
			global_job_queue->submit_job(gj);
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

		virtual void play_audio(audio_function _generator, float _volume = 1.0f, double _duration = -1.0) {

		}

		virtual corona_client_response remote_register_user(json _user)
		{
			corona_client_response response;

			try
			{
				response = client.register_user(_user);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_confirm_user(std::string _user_name, std::string _confirmation_code)
		{
			corona_client_response response;

			try
			{
				response = client.confirm_user(_user_name, _confirmation_code);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_send_user(std::string _user_name)
		{
			corona_client_response response;

			try
			{
				response = client.send_user(_user_name);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_login(std::string _user_name, std::string _password)
		{
			corona_client_response response;

			try
			{
				response = client.login(_user_name, _password);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;

		}

		virtual corona_client_response remote_login()
		{
			corona_client_response response;

			try {
				response = client.login();
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_set_password(std::string user_name, std::string validation_code, std::string password1, std::string password2)
		{
			corona_client_response response;

			try
			{
				response = client.set_password(user_name, validation_code, password1, password2);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_get_classes()
		{
			corona_client_response response;

			try
			{
				response = client.get_classes();
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_get_class(std::string class_name)
		{
			corona_client_response response;

			try
			{
				response = client.get_class(class_name);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_put_class(json _class_definition)
		{
			corona_client_response response;

			try
			{
				response = client.put_class(_class_definition);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_alter_class(json _class_definition)
		{
			corona_client_response response;

			try
			{
				response = client.alter_class(_class_definition);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}


		virtual corona_client_response remote_create_object(std::string class_name)
		{
			corona_client_response response;

			try
			{
				response = client.create_object(class_name);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_edit_object(std::string _class_name, int64_t _object_id, bool _include_children)
		{
			corona_client_response response;

			try
			{
				return client.edit_object(_class_name, _object_id, _include_children);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_get_object(std::string _class_name, int64_t _object_id, bool _include_children)
		{
			corona_client_response response;

			try
			{
				return client.get_object(_class_name, _object_id, _include_children);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}
		virtual corona_client_response remote_put_object(json _object)
		{
			corona_client_response response;

			try
			{
				return client.put_object(_object);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}
		virtual corona_client_response remote_run_object(json _object)
		{
			corona_client_response response;

			try
			{
				return client.run_object(_object);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}
		virtual corona_client_response remote_run_method(json _object)
		{
			corona_client_response response;

			try
			{
				return client.run_method(_object);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}
		virtual corona_client_response remote_delete_object(std::string _class_name, int64_t _object_id)
		{
			corona_client_response response;

			try
			{
				response = client.delete_object(_class_name, _object_id);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}
		virtual corona_client_response remote_query_objects(json _query)
		{
			corona_client_response response;

			try
			{
				return client.query_objects(_query);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_query(json query_body)
		{
			corona_client_response response;
			try {
				date_time dt;
				dt = date_time::now();
				log_command_start("query", "query_start", dt);
				timer tx;
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				json query_request = jp.create_object();
				query_request.put_member(token_field, token);
				query_request.put_member(data_field, query_body);
				response = client.query_objects(request);
				log_command_stop("query", "query_complete", tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}
			return response;
		}

		virtual corona_client_response remote_add_item_chest(json add_to_chest_request) override
		{
			corona_client_response response;

			try
			{
				response = client.add_item_chest(add_to_chest_request);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_remove_item_chest(json remove_from_chest_request)  override
		{
			corona_client_response response;

			try
			{
				response = client.remove_item_chest(remove_from_chest_request);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_move_item_chest(json move_chest_request)  override
		{
			corona_client_response response;

			try
			{
				response = client.move_item_chest(move_chest_request);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response remote_copy_object(json copy_request)  override
		{
			corona_client_response response;

			try
			{
				response = client.copy_objects(copy_request);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response  local_create_user(json user_information)
		{
			corona_client_response response;
			date_time dt;
			dt = date_time::now();
			log_command_start("create_user", user_information["Name"].as_string(), dt);
			timer tx;
			json_parser jp;
			json request = jp.create_object();
			json token = get_local_token();
			request.put_member(token_field, token);
			request.put_member("Data", user_information);
			json j = local_db->create_user(request);
			if (j.error())
				log_error(j, __FILE__, __LINE__);
			response = j;
			log_command_stop("create_user", "complete", tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response  local_login_user(json login_information)
		{

			corona_client_response response;
			date_time dt;
			dt = date_time::now();
			log_command_start("login_user", login_information["Name"].as_string(), dt);
			timer tx;
			json j = local_db->login_user(login_information);
			if (j.error())
				log_error(j, __FILE__, __LINE__);
			log_command_stop("login", j["Message"].as_string(), tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			response = j;
			return response;
		}

		virtual corona_client_response local_register_user(json _user) override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				request.copy_member(token_field, token);
				request.put_member("data", _user);
				json jresponse = local_db->create_user(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response local_confirm_user(std::string _user_name, std::string _confirmation_code) override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				request.copy_member(token_field, token);
				json data = jp.create_object();
				data.put_member(user_name_field, _user_name);
				data.put_member("access_code", _confirmation_code);
				request.put_member("data", data);
				json jresponse = local_db->user_confirm_code(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response local_send_user(std::string _user_name) override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				request.copy_member(token_field, token);
				json data = jp.create_object();
				data.put_member(user_name_field, _user_name);
				request.put_member("data", data);
				json jresponse = local_db->user_send_code(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response local_login(std::string _user_name, std::string _password) override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json data = jp.create_object();
				data.put_member(user_name_field, _user_name);
				data.put_member("password1", _password);
				data.put_member("password2", _password);
				request.put_member("data", data);
				json jresponse = local_db->login_user(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;

		}

		virtual corona_client_response local_login() override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				request.copy_member(token_field, token);
				json data = jp.create_object();
				request.put_member("data", data);
				json jresponse = local_db->login_user(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;

		}

		virtual corona_client_response local_set_password(std::string user_name, std::string validation_code, std::string password1, std::string password2)  override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				request.copy_member(token_field, token);
				json data = jp.create_object();
				data.put_member(user_name_field, user_name);
				data.put_member("password1", password1);
				data.put_member("password2", password2);
				data.put_member("validation_code", validation_code);
				request.put_member("data", data);
				json jresponse = local_db->set_user_password(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;

		}

		virtual corona_client_response local_get_classes()  override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				request.put_member(token_field, token);
				json data = jp.create_object();
				request.put_member("data", data);
				json jresponse = local_db->get_classes(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response local_get_class(std::string class_name)  override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				request.copy_member(token_field, token);
				request.put_member_string(class_name_field, class_name);
				json jresponse = local_db->get_class(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response local_put_class(json _class_definition)  override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				request.copy_member(token_field, token);
				request.put_member("data", _class_definition);
				json jresponse = local_db->put_class(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response local_alter_class(json _class_definition)  override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				request.copy_member(token_field, token);
				request.put_member("data", _class_definition);
				json jresponse = local_db->alter_class(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response local_add_item_chest(json add_to_chest_request) override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				request.copy_member(token_field, token);
				request.put_member("data", add_to_chest_request);
				json jresponse = local_db->add_item_chest(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;
		}

		virtual corona_client_response local_remove_item_chest(json remove_from_chest_request) override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				request.copy_member(token_field, token);
				request.put_member("data", remove_from_chest_request);
				json jresponse = local_db->remove_item_chest(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;

		}

		virtual corona_client_response local_move_item_chest(json move_chest_request) override
		{
			corona_client_response response;

			try
			{
				json_parser jp;
				json request = jp.create_object();
				json token = get_local_token();
				request.copy_member(token_field, token);
				request.put_member("data", move_chest_request);
				json jresponse = local_db->move_item_chest(request);
				response.set(jresponse);
			}
			catch (std::exception& exc)
			{
				response.success = false;
				response.message = exc.what();
			}

			return response;

		}

		time_t next_token_cache_check = 0;
		json local_token_cache;

		json current_user = json_parser().create_object();

		std::string get_user_name() const
		{
			return current_user[user_name_field].as_string();
		}

		std::string get_user_email() const
		{
			return current_user[user_email_field].as_string();
		}

		std::string get_user_team() const
		{
			std::string team = current_user["team_name"].as_string();
			return team;
		}

		virtual void log_error(corona_client_response& ccr, const char* _file = nullptr, int _line = 0)
		{
			log_warning(ccr.message, _file, _line);
		}

        lockable login_lock;

		json get_local_token()
		{
			scope_lock lockme(login_lock);
			time_t current_time = time(nullptr);
			if (current_time > next_token_cache_check) {
				json_parser jp;
				json login_request = jp.create_object();
				json user_data = jp.create_object();
				user_data.put_member("access_code", app->get_machine_id());
				user_data.put_member(user_name_field, app->get_user_display_name());
				user_data.put_member(user_email_field, app->get_user_email());
				login_request.put_member(data_field, user_data);
				json result = local_db->login_user_local(login_request);
				current_user = result["data"];
				if (!current_user.object())
					current_user = jp.create_object();
				local_token_cache = result[token_field];
				next_token_cache_check = current_time + 60; // cache for 60 seconds
				return result[token_field];
			}
			return local_token_cache;
		}

		virtual corona_client_response  local_create_object(std::string class_name)
		{
			corona_client_response response;
			date_time dt;
			dt = date_time::now();
			log_command_start("create_object", class_name, dt);

			json token = get_local_token();
			timer tx;
			json_parser jp;
			json request = jp.create_object();
			request.put_member(token_field, token);
			json data = jp.create_object();
			data.put_member(class_name_field, class_name);
			request.put_member(data_field, data);
			json j = local_db->create_object(request);
			log_command_stop("create_object", j[message_field].as_string(), tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			if (j.error())
				log_error(j, __FILE__, __LINE__);
			response = j;
			return response;
		}

		virtual corona_client_response  local_run_object(json object_information)
		{
			corona_client_response response;
			date_time dt;
			dt = date_time::now();
			log_command_start("run_object", object_information[class_name_field].as_string(), dt);
			timer tx;
			json token = get_local_token();

			json_parser jp;
			json request = object_information.clone();
			request.put_member(token_field, token);
			request.put_member(data_field, object_information);
			json j = local_db->run_object(request);
			if (j.error())
				log_error(j, __FILE__, __LINE__);
			response = j;
			log_command_stop("run_object", j[message_field].as_string(), tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response  local_run_method(json object_information)
		{
			corona_client_response response;
			date_time dt;
			dt = date_time::now();
			log_command_start("run_method", object_information[class_name_field].as_string(), dt);
			timer tx;
			json token = get_local_token();

			json_parser jp;
			json request = object_information.clone();
			request.put_member(token_field, token);
			request.put_member(data_field, object_information);
			json j = local_db->run_method(request);
			if (j.error())
				log_error(j, __FILE__, __LINE__);
			response = j;
			log_command_stop("run_method", j[message_field].as_string(), tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response  local_put_object(json object_information)
		{
			corona_client_response response;
			date_time dt;
			dt = date_time::now();
			log_command_start("put_object", object_information.object() ? object_information[class_name_field].as_string() : "[array]", dt);
			timer tx;
			json token = get_local_token();

			json_parser jp;
			json request = object_information.clone();
			request.put_member(token_field, token);
			request.put_member(data_field, object_information);
			json j = local_db->put_object(request);
			if (j.error())
				log_error(j, __FILE__, __LINE__);
			response = j;
			log_command_stop("put_object", j[message_field].as_string(), tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}


		virtual corona_client_response  local_get_object(json object_information)
		{
			corona_client_response response;
			date_time dt;
			dt = date_time::now();
			log_command_start("get_object", object_information[class_name_field].as_string(), dt);
			timer tx;
			json_parser jp;
			json request = object_information.clone();
			json token = get_local_token();
			request.put_member(token_field, token);
			json j = local_db->get_object(request);
			if (j.error())
				log_error(j, __FILE__, __LINE__);
			log_command_stop("get_object", j[message_field].as_string(), tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			response = j;
			return response;
		}

		virtual corona_client_response  local_edit_object(std::string _class_name, int64_t _object_id)
		{
			corona_client_response response;
			date_time dt;
			dt = date_time::now();
			log_command_start("edit_object", _class_name, dt);
			timer tx;
			json_parser jp;
			json request = jp.create_object();
			json data = jp.create_object();
			data.put_member(class_name_field, _class_name);
			data.put_member_i64(object_id_field, _object_id);
			json token = get_local_token();
			request.put_member("include_children", true);
			request.put_member(token_field, token);
			request.put_member(data_field, data);
			json j = local_db->edit_object(request);
			if (j.error())
				log_error(j, __FILE__, __LINE__);
			log_command_stop("edit_object", j[message_field].as_string(), tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			response = j;
			return response;
		}

		virtual corona_client_response  local_delete_object(json object_information)
		{
			corona_client_response response;
			date_time dt;
			dt = date_time::now();
			log_command_start("delete_object", object_information[class_name_field].as_string(), dt);
			timer tx;
			json request = object_information.clone();
			json token = get_local_token();
			request.put_member(token_field, token);
			json j = local_db->delete_object(request);
			if (j.error())
				log_error(j, __FILE__, __LINE__);

			log_command_stop("delete_object", j[message_field].as_string(), tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			response = j;
			return response;
		}

		virtual corona_client_response  local_query_objects(json query_information)
		{
			corona_client_response response;
			date_time dt;
			dt = date_time::now();
			log_command_start("query_objects", query_information[class_name_field].as_string(), dt);
			timer tx;
			json_parser jp;
			json request = jp.create_object();
			json token = get_local_token();
			query_information.put_member(token_field, token);
			json j = local_db->query(request);
			if (j.error())
				log_error(j, __FILE__, __LINE__);
			response = j;
			j = j[data_field];
			if (j.array()) {
				std::string rr = std::format("{0} items", j.size());
				log_information(rr);
			}
			log_command_stop("query_objects", j[message_field].as_string(), tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response  local_query(json query_body)
		{
			corona_client_response response;
			date_time dt;
			dt = date_time::now();
			log_command_start("query", "query_start", dt);
			timer tx;
			json_parser jp;
			json token = get_local_token();
			json query_request = query_body.clone();
			query_request.put_member(token_field, token);
			json j = local_db->query(query_request);
			if (j.error())
				log_error(j, __FILE__, __LINE__);
			response = j;
			j = j[data_field];
			if (j.array()) {
				std::string rr = std::format("{0} items", j.size());
				log_information(rr);
			}
			log_command_stop("query", "query_complete", tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response  local_copy_object(json _copy_params)
		{
			corona_client_response response;
			date_time dt;
			dt = date_time::now();
			log_command_start("copy_object", "start", dt);
			timer tx;
			json_parser jp;
			json request = jp.create_object();
			json token = get_local_token();
			request.put_member("include_children", true);
			request.put_member(token_field, token);
			request.put_member(data_field, _copy_params);
			json j = local_db->copy_object(request);
			if (j.error())
				log_error(j, __FILE__, __LINE__);
			log_command_stop("copy_object", j[message_field].as_string(), tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			response = j;
			return response;
		}

		virtual corona_client_response register_user(corona_instance _instance, json _user)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("register_user", "start", dt);
			corona_client_response response;
			timer tx;

			if (_instance == corona_instance::local)
			{
				response = local_register_user(_user);
			}
			else
			{
				response = remote_register_user(_user);
				if (!response.success) {
					log_error(response, __FILE__, __LINE__);
				}
			}

			log_command_stop("register_user", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;

		}

		virtual corona_client_response confirm_user(corona_instance _instance, std::string _user_name, std::string _confirmation_code)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("confirm_user", "start", dt);
			corona_client_response response;
			timer tx;

			if (_instance == corona_instance::local)
			{
				response = local_confirm_user(_user_name, _confirmation_code);
			}
			else
			{
				response = remote_confirm_user(_user_name, _confirmation_code);
				if (!response.success) {
					log_error(response, __FILE__, __LINE__);
				}
			}

			log_command_stop("confirm_user", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response send_user(corona_instance _instance, std::string _user_name)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("send_user", "start", dt);
			corona_client_response response;
			timer tx;

			if (_instance == corona_instance::local)
			{
				response = local_send_user(_user_name);
			}
			else
			{
				response = remote_send_user(_user_name);
				if (!response.success) {
					log_error(response, __FILE__, __LINE__);
				}
			}

			log_command_stop("send_user", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response login(corona_instance _instance, std::string _user_name, std::string _password)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("login", "start", dt);
			corona_client_response response;
			timer tx;

			if (_instance == corona_instance::local)
			{
				response = local_login(_user_name, _password);
			}
			else
			{
				response = remote_login(_user_name, _password);
				if (!response.success) {
					log_error(response, __FILE__, __LINE__);
				}
			}

			log_command_stop("login", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response login(corona_instance _instance)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("login", "start", dt);
			corona_client_response response;
			timer tx;

			if (_instance == corona_instance::local)
			{
				response = local_login("", "");
			}
			else
			{
				response = remote_login("", "");
				if (!response.success) {
					log_error(response, __FILE__, __LINE__);
				}
			}

			log_command_stop("send_user", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response set_password(corona_instance _instance, std::string user_name, std::string validation_code, std::string password1, std::string password2)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("set_password", "start", dt);
			corona_client_response response;
			timer tx;

			if (_instance == corona_instance::local)
			{
				response = local_set_password(user_name, validation_code, password1, password2);
			}
			else
			{
				response = remote_set_password(user_name, validation_code, password1, password2);
				if (!response.success) {
					log_error(response, __FILE__, __LINE__);
				}
			}

			log_command_stop("send_user", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response get_classes(corona_instance _instance)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("get_classes", "start", dt);
			corona_client_response response;
			timer tx;

			if (_instance == corona_instance::local)
			{
				response = local_get_classes();
			}
			else
			{
				response = remote_get_classes();
				if (!response.success) {
					log_error(response, __FILE__, __LINE__);
				}
			}

			log_command_stop("get_classes", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response get_class(corona_instance _instance, std::string class_name)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("get_class", "start", dt);
			corona_client_response response;
			timer tx;

			if (_instance == corona_instance::local)
			{
				response = local_get_class(class_name);
			}
			else
			{
				response = remote_get_class(class_name);
				if (!response.success) {
					log_error(response, __FILE__, __LINE__);
				}
			}

			log_command_stop("send_user", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response put_class(corona_instance _instance, json _class_data)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("get_class", "start", dt);
			corona_client_response response;
			timer tx;

			if (_instance == corona_instance::local)
			{
				response = local_put_class(_class_data);
			}
			else
			{
				response = remote_put_class(_class_data);
				if (!response.success) {
					log_error(response, __FILE__, __LINE__);
				}
			}

			log_command_stop("send_user", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response  create_object(corona_instance _instance, std::string class_name)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("create_object", class_name, dt);
			corona_client_response response;
			timer tx;

			if (_instance == corona_instance::local)
			{
				response = local_create_object(class_name);
			}
			else
			{
				response = remote_create_object(class_name);
				if (!response.success) {
					log_error(response, __FILE__, __LINE__);
				}
			}

			log_command_stop("create_object", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response  query(corona_instance _instance, json _query_body)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("query", "query_start", dt);
			corona_client_response response;
			timer tx;

			if (_instance == corona_instance::local)
			{
				response = local_query(_query_body);
			}
			else
			{
				response = remote_query(_query_body);
				if (!response.success) {
					log_error(response, __FILE__, __LINE__);
				}
			}

			log_command_stop("query", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response  put_object(corona_instance _instance, json object_information)
		{
			date_time dt;
			dt = date_time::now();
			timer tx;
			log_command_start("put_object", object_information[class_name_field].as_string(), dt);
			corona_client_response response;

			if (_instance == corona_instance::local)
			{
				response = local_put_object(object_information);
			}
			else
			{
				response = remote_put_object(object_information);
			}

			if (!response.success) {
				log_error(response, __FILE__, __LINE__);
			}

			log_command_stop("put_object", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response  run_object(corona_instance _instance, json object_information)
		{
			date_time dt;
			dt = date_time::now();
			timer tx;
			log_command_start("run_object", object_information[class_name_field].as_string(), dt);
			corona_client_response response;

			if (_instance == corona_instance::local)
			{
				response = local_run_object(object_information);
			}
			else
			{
				response = remote_run_object(object_information);
			}

			if (!response.success) {
				log_error(response, __FILE__, __LINE__);
			}

			log_command_stop("run_object", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response  run_method(corona_instance _instance, json object_information, std::string method_name)
		{
			date_time dt;
			dt = date_time::now();
			timer tx;
			log_command_start("run_method", object_information[class_name_field].as_string(), dt);
			corona_client_response response;

			object_information.put_member(method_path_field, method_name);

			if (_instance == corona_instance::local)
			{
				response = local_run_method(object_information);
			}
			else
			{
				response = remote_run_method(object_information);
			}

			if (!response.success) {
				log_error(response, __FILE__, __LINE__);
			}

			log_command_stop("run_object", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response  edit_object(corona_instance _instance, json object_information)
		{
			date_time dt;
			dt = date_time::now();
			timer tx;
			log_command_start("edit_object", object_information[class_name_field].as_string(), dt);
			corona_client_response response;

			std::string class_name = object_information[class_name_field].as_string();
			int64_t object_id = object_information[object_id_field].as_int64_t();

			if (_instance == corona_instance::local)
			{
				response = local_edit_object(class_name, object_id);
			}
			else
			{
				response = remote_edit_object(class_name, object_id, true);
			}

			if (!response.success) {
				log_error(response, __FILE__, __LINE__);
			}

			log_command_stop("edit_object", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}

		virtual corona_client_response  get_object(corona_instance _instance, object_reference _key)
		{
			corona_client_response response;
			json request = json_parser().create_object();
			request.put_member(class_name_field, _key.class_name);
			request.put_member_i64(object_id_field, _key.object_id);
			response = get_object(_instance, request);
			return response;
		}

		virtual corona_client_response  get_object(corona_instance _instance, json object_information)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("get_object", object_information[class_name_field].as_string(), dt);
			corona_client_response response;

			if (_instance == corona_instance::local)
			{
				response = local_get_object(object_information);
			}
			else
			{
				std::string class_name = object_information[class_name_field].as_string();
				int64_t object_id = object_information[object_id_field].as_int64_t();
				response = remote_get_object(class_name, object_id, false);
			}
			if (!response.success) {
				log_error(response, __FILE__, __LINE__);
			}

			return response;
		}

		virtual corona_client_response  delete_object(corona_instance _instance, json object_information)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("delete_object", object_information[class_name_field].as_string(), dt);
			corona_client_response response;

			if (_instance == corona_instance::local)
			{
				response = local_delete_object(object_information);
			}
			else
			{
				std::string class_name = object_information[class_name_field].as_string();
				int64_t object_id = object_information[object_id_field].as_int64_t();

				response = remote_delete_object(class_name, object_id);
			}
			if (!response.success) {
				log_error(response, __FILE__, __LINE__);
			}

			return response;
		}

		virtual corona_client_response  copy_object(corona_instance _instance, json _copy_request)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("copy_object", _copy_request[class_name_field].as_string(), dt);
			corona_client_response response;

			if (_instance == corona_instance::local)
			{
				response = local_copy_object(_copy_request);
			}
			else
			{
				response = remote_copy_object(_copy_request);
			}
			if (!response.success) {
				log_error(response, __FILE__, __LINE__);
			}

			return response;
		}

		virtual corona_client_response  query_objects(corona_instance _instance, json query_information)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("query_objects", query_information[class_name_field].as_string(), dt);
			timer tx;
			json_parser jp;
			json request = jp.create_object();
			json token = get_local_token();
			corona_client_response response;

			if (_instance == corona_instance::local)
			{
				response = local_query_objects(query_information);
			}
			else
			{
				response = remote_query_objects(query_information);
			}

			if (!response.success)
				log_error(response, __FILE__, __LINE__);

			if (response.data.array()) {
				std::string rr = std::format("{0} items", response.data.size());
				log_information(rr);
			}
			log_command_stop("query_objects", response.message, tx.get_elapsed_seconds(), 1, __FILE__, __LINE__);
			return response;
		}


		virtual corona_client_response add_item_chest(corona_instance _instance, json add_to_chest_request)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("add_item_chest", add_to_chest_request[class_name_field].as_string(), dt);
			corona_client_response response;

			if (_instance == corona_instance::local)
			{
				response = local_add_item_chest(add_to_chest_request);
			}
			else
			{
				response = remote_add_item_chest(add_to_chest_request);
			}

			if (!response.success) {
				log_error(response, __FILE__, __LINE__);
			}

			return response;
		}

		virtual corona_client_response remove_item_chest(corona_instance _instance, json remove_from_chest_request)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("remove_item_chest", remove_from_chest_request[class_name_field].as_string(), dt);
			corona_client_response response;

			if (_instance == corona_instance::local)
			{
				response = local_remove_item_chest(remove_from_chest_request);
			}
			else
			{
				response = remote_remove_item_chest(remove_from_chest_request);
			}

			if (!response.success) {
				log_error(response, __FILE__, __LINE__);
			}

			return response;
		}

		virtual corona_client_response move_item_chest(corona_instance _instance, json move_chest_request)
		{
			date_time dt;
			dt = date_time::now();
			log_command_start("move_item_chest", move_chest_request[class_name_field].as_string(), dt);
			corona_client_response response;

			if (_instance == corona_instance::local)
			{
				response = local_move_item_chest(move_chest_request);
			}
			else
			{
				response = remote_move_item_chest(move_chest_request);
			}

			if (!response.success) {
				log_error(response, __FILE__, __LINE__);
			}

			return response;
		}


	};
}

