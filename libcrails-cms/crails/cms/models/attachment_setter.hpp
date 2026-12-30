#pragma once
#include <memory>
#include <string_view>
#include <filesystem>
#include <crails/odb/connection.hpp>
#include <cstdlib>
#include "attachment.hpp"

template<typename MODEL>
void set_attachment_from_url(Crails::Odb::Connection& connection, std::shared_ptr<MODEL>& model, const std::string_view url)
{
  using namespace std;

  if (!model || url != model->as_attachment().get_url())
  {
    Crails::Odb::ConnectionHandle database(connection);
    const string by_id = Crails::Cms::Attachment::public_path + '/';
    filesystem::path filename = filesystem::path(url).filename().stem();

    if (url.find(by_id) == 0) // as returned by the file picker
    {
      const auto id = strtoul(string(url.substr(by_id.length())).c_str(), nullptr, 10);

      database.find_one(model, odb::query<MODEL>::id == id);
    }
    else if (filename.empty())
      model = nullptr;
    else
      database.find_one(model, odb::query<MODEL>::resource.like(filename.string() + '%'));
  }
}
