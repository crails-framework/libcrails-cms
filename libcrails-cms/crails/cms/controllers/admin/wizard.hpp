#pragma once
#include <crails/odb/controller.hpp>
#include <crails/i18n.hpp>
#include <crails/signin/session.hpp>
#include <crails/url.hpp>
#include <crails/utils/random_string.hpp>
#include "../../auth_providers.hpp"
#include "../../models/user.hpp"
#include "../../models/settings.hpp"

namespace Crails::Cms
{
  std::string_view get_wizard_template_path();

  template<typename TRAITS, typename SUPER>
  class AdminWizardController : public SUPER
  {
    static_assert(std::is_base_of_v<Crails::Cms::Controller, SUPER>, "SUPER must inherit Crails::Cms::Controller");
  protected:
    typedef SUPER                      Super;
    typedef typename TRAITS::UserModel UserModel;
    typedef typename TRAITS::Model     SettingsModel;
  public:
    AdminWizardController(Crails::Context& context) : Super(context)
    {
      Super::vars["layout"] = get_wizard_template_path();
      Super::vars["page_title"] = i18n::t("admin.wizard.title");
      Super::vars["page_subtitle"] = i18n::t("admin.wizard.subtitle");
    }

    void initialize()
    {
      const AuthProvider* creator = AuthProviders::instance().account_creator();

      if (!is_enabled())
        Super::respond_with(Crails::HttpStatus::forbidden);
      else if (!creator)
        Super::initialize();
      else
      {
        // the administrator is whoever signs in first
        auto user = current_user();

        if (!user)
          Super::redirect_to(creator->path() + "?return_to=" + Crails::Url::encode(std::string(Super::request.target())));
        else if (!user->is_admin())
          Super::respond_with(Crails::HttpStatus::forbidden);
        else
          Super::initialize();
      }
    }

    void show()
    {
      UserModel user;
      SettingsModel settings;

      Super::render("admin/wizard", {
        {"user",     reinterpret_cast<const Crails::Cms::User*>(&user)},
        {"settings", reinterpret_cast<const Crails::Cms::Settings*>(&settings)}
      });
    }

    void update()
    {
      UserModel admin;
      SettingsModel settings;

      settings.edit(Super::params["setting"]);
      if (!AuthProviders::instance().account_creator())
      {
        admin.edit(Super::params["user"]);
        admin.set_role(Crails::Cms::AdminRole);
        if (!AuthProviders::instance().password_signin_enabled())
          admin.set_password(Crails::generate_secure_token()); // unused, and known to nobody
        Super::database.save(admin);
      }
      Super::database.save(settings);
      Super::redirect_to("/admin");
    }

  private:
    std::shared_ptr<UserModel> current_user()
    {
      Crails::Session<UserModel> session(Super::database, Super::session);

      return session.get_current_user();
    }

    bool is_enabled()
    {
      return Super::database.count(odb::query<SettingsModel>(true)) == 0;
    }
  };
}
