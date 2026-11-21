#pragma once


/*

Now that you wrote the open api wrapper, and the class generator from it, you can just 
generate all this stuff... or just use C# on the client end.

*/

namespace corona
{


	class corona_client : public corona_client_interface
	{
	public:
		std::string host;
		int port;
		std::string base_path;
		std::string authorization_header;

		corona_client()
		{
			;
		}

		virtual ~corona_client()
		{
			;
		}

		virtual corona_client_response register_user(json _user) override
		{
			corona_client_response result;

			json_parser jp;
			http_client cc;

			authorization_header = "";

			std::string header = "Content-Type: application/json\r\n";

			json payload = jp.create_object();
			payload.put_member("data", _user);

			std::string path = base_path + "/corona/login/createuser";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response confirm_user(std::string user_name, std::string confirmation_code) override
		{
			json_parser jp;

			corona_client_response result;

			http_client cc;

			authorization_header = "";

			std::string header = "Content-Type: application/json\r\n";

			json payload = jp.create_object();
			json data = jp.create_object();
			data.put_member("user_name", user_name);
			data.put_member("validation_code", confirmation_code);

			std::string path = base_path + "corona/login/confirmuser";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;

		}

		virtual corona_client_response send_user(std::string user_name) override
		{
			corona_client_response result;

			json_parser jp;
			http_client cc;

			authorization_header = "";

			std::string header = "Content-Type: application/json\r\n";

			json payload = jp.create_object();
			json data = jp.create_object();
			data.put_member("user_name", user_name);
			payload.put_member("data", data);

			std::string path = base_path + "/corona/login/senduser";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;

		}

		std::string user_name;
		std::string user_password;

		virtual corona_client_response login(std::string _user_name, std::string _password) override
		{
			corona_client_response result;

			user_name = _user_name;
			user_password = _password;

			result = login();

			return result;
		}

		virtual corona_client_response login() override
		{
			corona_client_response result;

			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			json data = jp.create_object();
			data.put_member("user_name", user_name);
			data.put_member("password", user_password);
			payload.put_member("data", data);

			std::string path = base_path + "/corona/login/loginuser";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			if (result.success)
			{
				authorization_header = "Authorization: Bearer " + result.data[token_field].as_string();
			}
			else
			{
				authorization_header = "";
			}

			return result;
		}

		virtual corona_client_response set_password(std::string user_name, std::string validation_code, std::string password1, std::string password2) override
		{
			corona_client_response result;

			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			json data = jp.create_object();
			data.put_member("user_name", user_name);
			data.put_member("validation_code", validation_code);
			data.put_member("password1", password1);
			data.put_member("password2", password2);
			payload.put_member("data", data);

			std::string path = base_path + "/corona/login/passworduser";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response get_classes() override
		{
			corona_client_response result;

			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			std::string path = base_path + "/corona/classes/get";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response get_class(std::string class_name) override
		{
			corona_client_response result;

			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			payload.put_member("class_name", class_name);

			std::string path = base_path + "/corona/classes/get/details/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response put_class(json _class_definition) override
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			payload.put_member("data", _class_definition);

			std::string path = base_path + "/corona/classes/put/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response alter_class(json _class_definition) override
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			payload.put_member("data", _class_definition);

			std::string path = base_path + "/corona/classes/alter/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response create_object(std::string _class_name) override
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			json data = jp.create_object();

			data.put_member(class_name_field, _class_name);

			payload.put_member("data", data);

			std::string path = base_path + "/corona/objects/create/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}


		virtual corona_client_response edit_object(std::string _class_name, int64_t _object_id, bool _object_id_field) override
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			json data = jp.create_object();

			data.put_member(class_name_field, _class_name);
			data.put_member(object_id_field, _object_id);
			data.put_member("include_children", true);

			payload.put_member("data", data);

			std::string path = base_path + "/corona/objects/get/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response get_object(std::string _class_name, int64_t _object_id, bool _include_children) override
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			json data = jp.create_object();

			data.put_member(class_name_field, _class_name);
			data.put_member(object_id_field, _object_id);
			data.put_member("include_children", _include_children);

			payload.put_member("data", data);

			std::string path = base_path + "/corona/objects/get/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response put_object(json _object) override
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			payload.put_member("data", _object);

			std::string path = base_path + "/corona/objects/put/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response run_object(json _object) override
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			payload.put_member("data", _object);

			std::string path = base_path + "/corona/objects/run/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response run_method(json _object) override
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			payload.put_member("data", _object);

			std::string path = base_path + "/corona/objects/run_method/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response delete_object(std::string _class_name, int64_t _object_id) override
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			json payload = jp.create_object();
			json data = jp.create_object();

			data.put_member(class_name_field, _class_name);
			data.put_member(object_id_field, _object_id);

			payload.put_member("data", data);

			std::string path = base_path + "/corona/objects/delete/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response query_objects(json _query) override
		{
			corona_client_response result;

			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			std::string path = base_path + "/corona/objects/query/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), _query, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response copy_objects(json _copy) override
		{
			corona_client_response result;

			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			std::string path = base_path + "/corona/objects/copy/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), _copy, header.c_str());

			result = params;

			return result;
		}

		virtual corona_client_response add_item_chest(json add_to_chest_request)
		{
			corona_client_response result;

			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			std::string path = base_path + "/corona/chest/add/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), add_to_chest_request, header.c_str());

			result = params;

			return result;

		}

		virtual corona_client_response remove_item_chest(json remove_from_chest_request)
		{
			corona_client_response result;

			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			std::string path = base_path + "/corona/chest/remove/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), remove_from_chest_request, header.c_str());

			result = params;

			return result;

		}

		// Starts a PayPal purchase and, if _open_browser, opens the PayPal page.
		// Keep data["purchase_key"] and poll purchase_status until data["status"] is "completed" or "failed".
		virtual corona_client_response buy_zennies(std::string _package_id, bool _open_browser = true)
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;
			std::string header = "Content-Type: application/json\r\n" + authorization_header;
			json payload = jp.create_object();
			payload.put_member("package_id", _package_id);
			std::string path = base_path + "/corona/zenny/buy/";
			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());
			result = params;
			if (result.success and _open_browser) {
				std::string url = result.data["approve_url"].as_string();
				if (url.starts_with("https://")) {
					::ShellExecuteA(NULL, "open", url.c_str(), NULL, NULL, SW_SHOWNORMAL);
				}
			}
			return result;
		}

		virtual corona_client_response purchase_status(std::string _purchase_key)
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;
			std::string header = "Content-Type: application/json\r\n" + authorization_header;
			json payload = jp.create_object();
			payload.put_member("purchase_key", _purchase_key);
			std::string path = base_path + "/corona/zenny/purchase_status/";
			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());
			result = params;
			return result;
		}

		virtual corona_client_response start_model(std::string _model_name, std::string _run_name = "")
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;
			std::string header = "Content-Type: application/json\r\n" + authorization_header;
			json payload = jp.create_object();
			payload.put_member("model_name", _model_name);
			if (not _run_name.empty())
				payload.put_member("run_name", _run_name);
			std::string path = base_path + "/corona/model/start/";
			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());
			result = params;
			return result;
		}

		virtual corona_client_response stop_model(std::string _run_key)
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;
			std::string header = "Content-Type: application/json\r\n" + authorization_header;
			json payload = jp.create_object();
			payload.put_member("run_key", _run_key);
			std::string path = base_path + "/corona/model/stop/";
			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());
			result = params;
			return result;
		}

		// after logging in again: reopen a rental by run_key (free; refreshes the run's token)
		virtual corona_client_response resume_model(std::string _run_key)
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;
			std::string header = "Content-Type: application/json\r\n" + authorization_header;
			json payload = jp.create_object();
			payload.put_member("run_key", _run_key);
			std::string path = base_path + "/corona/model/resume/";
			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());
			result = params;
			return result;
		}

		// _input_device: "keyboard" or "gamepad0".."gamepad3".  _messages: a json array (one input frame),
		// or an empty array to just fetch the state.
		virtual corona_client_response send_message(std::string _run_key, std::string _input_device, json _messages)
		{
			corona_client_response result;
			json_parser jp;
			http_client cc;
			std::string header = "Content-Type: application/json\r\n" + authorization_header;
			json payload = jp.create_object();
			payload.put_member("run_key", _run_key);
			payload.put_member("input_device", _input_device);
			if (_messages.array() and _messages.size() > 0)
				payload.put_member("messages", _messages);
			std::string path = base_path + "/corona/model/send_message/";
			http_params params = cc.post(host.c_str(), port, path.c_str(), payload, header.c_str());
			result = params;
			return result;
		}

		virtual corona_client_response move_item_chest(json move_chest_request)
		{
			corona_client_response result;

			json_parser jp;
			http_client cc;

			std::string header = "Content-Type: application/json\r\n" + authorization_header;

			std::string path = base_path + "/corona/chest/move/";

			http_params params = cc.post(host.c_str(), port, path.c_str(), move_chest_request, header.c_str());

			result = params;

			return result;

		}

	};

}

