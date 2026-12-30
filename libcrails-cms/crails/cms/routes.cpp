#include "routes.hpp"
#include "controllers/style.hpp"
#include "controllers/sitemap.hpp"
#include "controllers/locale_swap.hpp"
#include <crails/controller/i18n.hpp>
#include <crails/consent/controller.hpp>
#include <crails/consent/registry.hpp>

namespace Crails::Cms
{
  static void initialize_consent()
  {
    auto& registry = Crails::Consent::Registry::singleton::require();

    if (!registry.find_category("analytics"))
      registry.declare_category({"analytics"});
    if (!registry.is_declared_cookie("_pk_id"))
      registry.declare({"matomo", "analytics", {"_pk_*"}});
  }

  void initialize_cms_routes(Crails::Router& router)
  {
    if (Crails::Consent::Registry::singleton::get())
      initialize_consent();
    Crails::Consent::mount(router);
    router.match_action("POST", "/cms/locale/:lang", LocaleSwapController, update);
    router.match_action("GET",  "/cms/locale/:lang", I18nController, json_locale);
    router.match_action("GET",  "/cms/locale/", I18nController, json_locale);
    router.match_action("GET",  "/cms/style", StyleController, show);
  }

  void Routes::register_sitemap_routes(Crails::Router& router, const std::string& prefix)
  {
    router.match("GET", "robots.txt", std::bind(
      &SiteMap::Controller::handle_robots_request,
      std::placeholders::_1, prefix, std::placeholders::_2
    ));
    router.scope(prefix, [this, &router]()
    {
      set_path_for<SiteMap::Controller>(router);
      router.match("GET", "/json", SiteMap::Controller::as_json_request);
      router.match("GET", "/", SiteMap::Controller::handle_request);
      router.match("GET", "/:index", SiteMap::Controller::handle_request);
    });
  }
}
