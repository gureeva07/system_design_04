#include "UserHandlers.hpp"
#include "../AuthHelper.hpp"
#include "../MongoHelper.hpp"

#include <mongoc/mongoc.h>
#include <userver/formats/json/value_builder.hpp>
#include <userver/formats/json/serialize.hpp>
#include <userver/server/http/http_status.hpp>

namespace social {

namespace json = userver::formats::json;

std::string UsersHandler::HandleRequestThrow(
    const userver::server::http::HttpRequest& req,
    userver::server::request::RequestContext&) const {

  RequireAuth(req);

  if (req.HasArg("login")) {
    bson_t* filter = BCON_NEW("login", BCON_UTF8(req.GetArg("login").c_str()));
    auto doc_json  = MongoHelper::Instance().FindOne("users", filter);
    bson_destroy(filter);

    if (!doc_json) {
      req.SetResponseStatus(userver::server::http::HttpStatus::kNotFound);
      return R"({"error":"User not found"})";
    }

    bson_error_t err;
    bson_t* doc = bson_new_from_json(
        reinterpret_cast<const uint8_t*>(doc_json->c_str()), doc_json->size(), &err);

    json::ValueBuilder resp;
    resp["login"] = MongoHelper::GetStr(doc, "login");
    resp["first_name"] = MongoHelper::GetStr(doc, "first_name");
    resp["last_name"] = MongoHelper::GetStr(doc, "last_name");
    bson_destroy(doc);

    return json::ToString(resp.ExtractValue());
  }

  // поиск по подстроке в имени или фамилии
  if (req.HasArg("name")) {
    std::string mask = req.GetArg("name");

    bson_t* filter = BCON_NEW(
        "$or", "[",
            "{", "first_name", "{", "$regex", BCON_UTF8(mask.c_str()), "$options", "i", "}", "}",
            "{", "last_name",  "{", "$regex", BCON_UTF8(mask.c_str()), "$options", "i", "}", "}",
        "]");

    auto docs = MongoHelper::Instance().Find("users", filter);
    bson_destroy(filter);

    json::ValueBuilder arr(json::Type::kArray);
    for (const auto& item : docs) {
      bson_error_t err;
      bson_t* doc = bson_new_from_json(
          reinterpret_cast<const uint8_t*>(item.c_str()), item.size(), &err);

      json::ValueBuilder user;
      user["login"] = MongoHelper::GetStr(doc, "login");
      user["first_name"] = MongoHelper::GetStr(doc, "first_name");
      user["last_name"] = MongoHelper::GetStr(doc, "last_name");
      arr.PushBack(user.ExtractValue());
      bson_destroy(doc);
    }

    return json::ToString(arr.ExtractValue());
  }

  req.SetResponseStatus(userver::server::http::HttpStatus::kBadRequest);
  return R"({"error":"Provide 'login' or 'name' query parameter"})";
}

}  // namespace social
