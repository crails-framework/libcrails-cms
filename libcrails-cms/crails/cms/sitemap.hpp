#pragma once
#include <crails/utils/singleton.hpp>
#include <crails/render_target.hpp>
#include <crails/datatree.hpp>
#include <vector>
#include <map>
#include <string_view>
#include <sstream>
#include <ctime>
#include <memory>

namespace Crails::Odb { class Connection; }

namespace Crails::Cms::SiteMap
{
  struct Url
  {
    std::string title;
    std::string location;
    std::time_t updated_at;
    char        priority = 5;
  };

  typedef std::vector<Url> UrlSet;

  struct Index
  {
    virtual ~Index() {}
    // Query through this connection: it reaches the database of the current request
    virtual UrlSet url_set(Crails::Odb::Connection&) const = 0;
    void render(const std::string& host_url, RenderTarget&, Crails::Odb::Connection&) const;
    void merge(Data, Crails::Odb::Connection&) const;
  };

  struct Map : public std::map<std::string, std::unique_ptr<Index>>
  {
    void render(const std::string& host_url, RenderTarget&, Crails::Odb::Connection&) const;
    void merge(Data, Crails::Odb::Connection&) const;
  };
}
