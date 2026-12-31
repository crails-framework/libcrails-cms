#pragma once
#include <crails/signin/session_controller.hpp>
#include <crails/signin/password.hpp>
#include <crails/i18n.hpp>
#include <crails/url.hpp>
#include "../../auth_providers.hpp"

namespace Crails::Cms
{
  template<typename USERSPACE_TRAITS, typename SUPER>
  class SessionController : public Crails::SessionController<typename USERSPACE_TRAITS::UserModel, SUPER>
  {
    typedef typename USERSPACE_TRAITS::UserModel UserModel;
    typedef Crails::SessionController<typename USERSPACE_TRAITS::UserModel, SUPER> Super;
  public:
    static constexpr const char* signin_path = USERSPACE_TRAITS::signin_path;

    SessionController(Crails::Context& context) : Super(context)
    {
      Super::vars["local_route"] = signin_path;
    }

    void new_()
    {
      const AuthProviders& providers = AuthProviders::instance();

      if (!providers.password_signin_enabled() && providers.list().size() == 1)
      {
        std::string destination = providers.list().front().path();

        if (Super::params["redirect_to"].exists())
          destination += "?return_to=" + Crails::Url::encode(Super::params["redirect_to"].template as<std::string>());
        Super::redirect_to(destination);
      }
      else
        Super::render("session/new");
    }

    void on_session_created() override
    {
      Super::session["auth_provider"].destroy();
      if (Super::params["redirect_to"].exists())
        Super::redirect_to(Super::params["redirect_to"].template as<std::string>());
      else
        Super::redirect_to("/");
    }

    void on_session_destroyed() override
    {
      const std::string name = Super::session["auth_provider"].template defaults_to<std::string>("");
      const AuthProvider* provider = AuthProviders::instance().find(name);

      Super::session["auth_provider"].destroy();
      Super::redirect_to(provider ? provider->path() + "/logout" : std::string("/"));
    }

    void on_session_not_created() override
    {
      Super::flash["error"] = i18n::t("session.invalid-credentials");
      if (Super::params["redirect_to"].exists())
        Super::redirect_to(Super::params["redirect_to"].template as<std::string>());
      else
      {
        Super::response.set_status_code(Crails::HttpStatus::unprocessable_entity);
        new_();
      }
    }

  private:
    std::shared_ptr<UserModel> find_user() override
    {
      static const Crails::Cms::Password anon_password(std::string("trololo"));
      const std::string          password = Super::params["password"].template as<std::string>();
      Crails::Cms::Password      user_hash;
      std::shared_ptr<UserModel> user;

      if (!AuthProviders::instance().password_signin_enabled())
        return nullptr;
      Super::database.find_one(
        user,
        odb::query<UserModel>::email == Super::params["email"].template as<std::string>()
      );
      user_hash = user ? Crails::Cms::Password::from_hash(user->get_password()) : anon_password;
      return user_hash == password ? user : nullptr;
    }
  };
}
