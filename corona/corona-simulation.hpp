#pragma once

namespace corona
{
	class simulation
	{
	public:
		std::string					simulation_owner;
		std::vector<std::string>	simulation_members;
		std::string 				simulation_code;
	};


	class simulator : public simulator_base
	{
		corona_database* db;
		std::vector<corona::gaming::game> simulations;

	public:

		virtual std::shared_ptr<corona_object> construct(json obj)
		{
			std::shared_ptr<corona_object> cob;
			json jp;
            std::string class_name = obj["class_name"].as_string();
			if (class_name == "game_base")
			{
                
			}
			else if (class_name == "timepoint_change")
			{
				cob = std::make_shared<gaming::timepoint_change>(db);
			}
			else if (class_name == "value_change")
			{
				cob = std::make_shared<gaming::value_change>(db);
			}
			else if (class_name == "audio_change")
			{
				cob = std::make_shared<gaming::audio_change>(db);
			}
			else if (class_name == "timepoint")
			{
				cob = std::make_shared<gaming::timepoint>(db);
			}
			else if (class_name == "animation")
			{
				cob = std::make_shared<gaming::animation>(db);
			}
			else if (class_name == "frame")
			{
				cob = std::make_shared<gaming::frame>(db);
			}
			else if (class_name == "bitmap_frame")
			{
				cob = std::make_shared<gaming::bitmap_frame>(db);
			}
			else if (class_name == "vector_frame")
			{
				cob = std::make_shared<gaming::vector_frame>(db);
			}
			else if (class_name == "piece_type")
			{
				cob = std::make_shared<gaming::piece_type>(db);
			}
			else if (class_name == "piece")
			{
				cob = std::make_shared<gaming::piece>(db);
			}
			else if (class_name == "actor")
			{
				cob = std::make_shared<gaming::actor>(db);
			}
			else if (class_name == "player")
			{
				cob = std::make_shared<gaming::player>(db);
			}
			else if (class_name == "npc")
			{
				cob = std::make_shared<gaming::npc>(db);
			}
			else if (class_name == "feature")
			{
				cob = std::make_shared<gaming::feature>(db);
			}
			else if (class_name == "use_plate")
			{
				cob = std::make_shared<gaming::use_plate>(db);
			}
			else if (class_name == "spawn")
			{
				cob = std::make_shared<gaming::spawn>(db);
			}
			else if (class_name == "player_spawn")
			{
				cob = std::make_shared<gaming::player_spawn>(db);
			}
			else if (class_name == "npc_spawn")
			{
				cob = std::make_shared<gaming::npc_spawn>(db);
			}
			else if (class_name == "loot_box")
			{
				cob = std::make_shared<gaming::lootbox>(db);
			}
			else if (class_name == "loot_spot")
			{
				cob = std::make_shared<gaming::lootspot>(db);
			}
			else if (class_name == "wall")
			{
				cob = std::make_shared<gaming::wall>(db);
			}
			else if (class_name == "switcher")
			{
				cob = std::make_shared<gaming::switcher>(db);
			}
			else if (class_name == "door")
			{
				cob = std::make_shared<gaming::door>(db);
			}
			else if (class_name == "surface")
			{
				cob = std::make_shared<gaming::surface>(db);
			}
			else if (class_name == "decoration")
			{
				cob = std::make_shared<gaming::decoration>(db);
			}
			else if (class_name == "light")
			{
				cob = std::make_shared<gaming::light>(db);
			}
			else if (class_name == "spot_light")
			{
				cob = std::make_shared<gaming::spot_light>(db);
			}
			else if (class_name == "globe_light")
			{
				cob = std::make_shared<gaming::globe_light>(db);
			}
			else if (class_name == "camera")
			{
				cob = std::make_shared<gaming::camera>(db);
			}
			else if (class_name == "effect")
			{
				cob = std::make_shared<gaming::effect>(db);
			}
			else if (class_name == "carryable")
			{
				cob = std::make_shared<gaming::carryable>(db);
			}
			else if (class_name == "consumable")
			{
				cob = std::make_shared<gaming::consumable>(db);
			}
			else if (class_name == "tool")
			{
				cob = std::make_shared<gaming::tool>(db);
			}
			else if (class_name == "firearm")
			{
				cob = std::make_shared<gaming::firearm>(db);
			}
			else if (class_name == "magazine")
			{
				cob = std::make_shared<gaming::magazine>(db);
			}
			else if (class_name == "ammunition")
			{
				cob = std::make_shared<gaming::ammunition>(db);
			}
			else if (class_name == "shot")
			{
				cob = std::make_shared<gaming::shot>(db);
			}
			else if (class_name == "wand")
			{
				cob = std::make_shared<gaming::wand>(db);
			}
			else if (class_name == "spell")
			{
				cob = std::make_shared<gaming::spell>(db);
			}
			else if (class_name == "stick")
			{
				cob = std::make_shared<gaming::stick>(db);
			}
			else if (class_name == "hit")
			{
				cob = std::make_shared<gaming::hit>(db);
			}
			else if (class_name == "map")
			{
				cob = std::make_shared<gaming::map>(db);
			}
			else if (class_name == "top_down_adventure")
			{
				cob = std::make_shared<gaming::top_down_adventure>(db);
			}

			if (cob) {
                cob->put_json(obj);
            }

			return cob;
		}

		virtual std::shared_ptr<corona_object> get_object(std::string _token, object_summary os)
		{
			std::shared_ptr<corona_object> object;
			std::string user_name;

			if (db->check_token(_token, user_name)) {

				json_parser jp;
				json request = jp.create_object();
				request.put_member(token_field, _token);
				request.put_member_string(class_name_field, os.reference.class_name);
				request.put_member_i64(class_name_field, os.reference.object_id);

				corona_client_response ccr;
				json response = db->get_object(request);
				ccr.set(response);
				if (ccr.success)
				{
                    std::string class_name = ccr.data[class_name_field].as_string();
					object = construct(ccr.data);
				}
			}
			return object;
		}

		virtual std::shared_ptr<corona_object> create_object(std::string _token, std::string _class_name)
		{
			std::shared_ptr<corona_object> object;
			std::string user_name;

			if (db->check_token(_token, user_name)) {

				json_parser jp;
				json request = jp.create_object();
				request.put_member(token_field, _token);
				request.put_member_string(class_name_field, _class_name);
				json_parser jp;
				json data = jp.create_object();
				data.put_member(class_name_field, _class_name);
				request.put_member(data_field, data);
				corona_client_response ccr;
				json response = db->create_object(request);
				ccr.set(response);
				if (ccr.success)
				{
					std::string class_name = ccr.data[class_name_field].as_string();
					object = construct(ccr.data);
				}
			}
			return object;
		}

		virtual void save_object(std::string _token, std::shared_ptr<corona_object> _object)
		{
			std::shared_ptr<corona_object> object;
			std::string user_name;

			if (db->check_token(_token, user_name)) {
				json_parser jp;
				json request = jp.create_object();
				request.put_member(token_field, _token);
				json data = jp.create_object();
				_object->get_json(data);
				request.put_member(data_field, data);
				json response = db->put_object(request);
				corona_client_response ccr;
				ccr.set(response);
                if (ccr.success)
                {
					_object->put_json(ccr.data);
                }
			}
		}

		template <typename T>
		std::shared_ptr<T> get_object(std::string _token, object_summary os)
		{
			std::shared_ptr<T> result;
			auto t = get_object(_token, os);
            if (t && std::dynamic_pointer_cast<T>(t))
            {
                result = std::dynamic_pointer_cast<T>(t);
            }
			return result;
		}

		virtual std::vector<object_summary> get_simulations(std::string _token)
		{
			std::vector<object_summary> summary;
			std::string user_name;

			if (db->check_token(_token, user_name)) {

				json_parser jp;
				json request = jp.create_object();
				request.put_member(token_field, _token);
				request.put_member_string(class_name_field, "game");

				json filter = jp.create_object();
				filter.put_member("owner", user_name);
				request.put_member("filter", filter);

				corona_client_response ccr;
				json response = db->query_class(request);
				ccr.set(response);
				if (ccr.success)
				{
					for (int i = 0; i < ccr.data.size(); i++) {
						object_summary os;
						json t = ccr.data.get_element(i);
						os.put_json(t);
						summary.push_back(os);
					}
				}
			}
			return summary;
		}

		virtual std::vector<object_summary> get_maps(std::string _token)
		{
			std::vector<object_summary> summary;
			std::string user_name;

			if (db->check_token(_token, user_name)) {

				json_parser jp;
				json request = jp.create_object();
				request.put_member(token_field, _token);
				request.put_member_string(class_name_field, "map");

				json filter = jp.create_object();
				request.put_member("filter", filter);

				corona_client_response ccr;
				json response = db->query_class(request);
				ccr.set(response);
				if (ccr.success)
				{
					for (int i = 0; i < ccr.data.size(); i++) {
						object_summary os;
						json t = ccr.data.get_element(i);
						os.put_json(t);
						summary.push_back(os);
					}
				}
			}
			return summary;
		}

		virtual object_summary create_simulation(std::string _token, object_summary& _map, std::vector<std::string> _invitees)
		{
			object_summary new_simulation;
			std::string user_name;
			json_parser jp;

			std::shared_ptr<gaming::top_down_adventure> new_game = std::make_shared<gaming::top_down_adventure>(db);

			if (db->check_token(_token, user_name)) {

                new_game->owner = user_name;
				new_game->name = _map.name;
                new_game->description = _map.description;
                new_game->members = _invitees;

				std::shared_ptr<gaming::map> pmap = get_object<gaming::map>(_token, _map);
				if (pmap) {
					
					if (pmap->tile_strings.size() > 0)
					{
						DirectX::XMVECTOR icurrent = DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f);
						DirectX::XMVECTOR irow = DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
						DirectX::XMVECTOR icol = DirectX::XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f);
						DirectX::XMVECTOR tile_position = DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f);

						for (auto& ts : pmap->tile_strings) {
							auto row = split(ts, ' ');
							for (auto pa : row)
							{
                                json filter = jp.create_object();
								filter.put_member_string("class_name", "piece_type");
								filter.put_member_string("piece_code", pa);
								auto pt = db->select_object(user_name, filter, false);
								if (pt.array()) pt = pt.get_first_element();
                                std::shared_ptr<gaming::piece_type> ptype = std::make_shared<gaming::piece_type>(db);
								if (ptype) {
									ptype->put_json(pt);					
                                    auto new_piece_object = create_object(_token, ptype->piece_class_name);
                                    auto new_piece = std::dynamic_pointer_cast<gaming::piece>(new_piece_object);
									if (new_piece) {
                                        new_piece->position = DirectX::XMVectorMultiply(icurrent, pmap->tile_size);
                                        new_piece->size = pmap->tile_size;
                                        new_piece->animations = ptype->animations;
										new_piece->mass = ptype->mass;
										new_piece->full_health = ptype->full_health;									
										new_game->pieces.push_back(new_piece);
									}
								}
								icurrent = DirectX::XMVectorAdd(icurrent, icol);
							}
							DirectX::XMVectorSetX(icurrent, 0.0f);
							icurrent = DirectX::XMVectorAdd(icurrent, irow);
						}
					}

				}

                save_object(_token, new_game);
                new_simulation.description = new_game->description;
                new_simulation.name = new_game->name;
                new_simulation.reference.class_name = new_game->class_name;
                new_simulation.reference.object_id = new_game->object_id;
			}
			return new_simulation;
		}

		virtual object_summary run_simulation(std::string _token, object_summary& _simulation)
		{
			auto sim = get_object(_token, _simulation);
            if (sim)
            {
                auto jsim = std::dynamic_pointer_cast<gaming::game>(sim);
				if (jsim) {
					global_job_queue->submit_job(jsim.get());
				}
            }
		}

		virtual object_summary join_simulation(std::string _token, object_summary& _map)
		{

		}

		virtual json send_message(std::string _token, object_summary& _map, json _message)
		{

		}
	};
}
