#pragma once
#include <crails/oauth/controller.hpp>
#include <crails/oauth/openid_connect.hpp>
#include <crails/logger.hpp>
#include <crails/utils/random_string.hpp>
#include <type_traits>
#include "../../auth_providers.hpp"
#include "../../models/user.hpp"

namespace Crails::Cms
{
  template<typename TRAITS, typename SUPER, typename API>
  class OAuthController : public Crails::OAuth::Controller<typename TRAITS::UserModel, API, SUPER>
  {
    typedef typename TRAITS::UserModel UserModel;
    typedef Crails::OAuth::Controller<UserModel, API, SUPER> Super;
  public:
    OAuthController(Crails::Context& context) : Super(context)
    {
    }

    void initialize()
    {
      // the routes are /auth/<name>[/callback|/logout]
      const std::string uri    = Super::params["uri"].template defaults_to<std::string>("");
      const std::string prefix = "/auth/";

      if (uri.compare(0, prefix.length(), prefix) == 0)
        provider = AuthProviders::instance().find(uri.substr(prefix.length(), uri.find('/', prefix.length()) - prefix.length()));
      if (provider)
        Super::initialize();
      else
        Super::respond_with(Crails::HttpStatus::not_found);
    }

    Crails::OAuth::Settings settings() const override
    {
      return provider->settings();
    }

    boost::asio::awaitable<std::shared_ptr<UserModel>> find_user(const std::string& email) override
    {
      std::shared_ptr<UserModel> user;

      Super::database.find_one(user, odb::query<UserModel>::email == email);
      co_return user;
    }

    boost::asio::awaitable<bool> is_acceptable_new_user(API&) const override
    {
      co_return provider->new_account_role.has_value();
    }

    boost::asio::awaitable<std::shared_ptr<UserModel>> create_user(API& api) override
    {
      const std::string email     = co_await api.get_user_email();
      const std::string firstname = co_await api.get_user_firstname();
      const std::string lastname  = co_await api.get_user_lastname();
      std::shared_ptr<UserModel> user = std::make_shared<UserModel>();
      std::shared_ptr<UserModel> admin;

      user->set_email(email);
      user->set_password(Crails::generate_secure_token());
      user->set_firstname(firstname);
      user->set_lastname(lastname);
      Super::database.find_one(admin, odb::query<UserModel>((odb::query<UserModel>::role == AdminRole) + "LIMIT 1"));
      user->set_role(admin ? *provider->new_account_role : AdminRole);
      Super::database.save(*user);
      co_return user;
    }

    boost::asio::awaitable<void> update_user(API& api, UserModel& user) override
    {
      // fill in what is missing, without overwriting what was edited here
      if (user.get_firstname().empty() && user.get_lastname().empty())
      {
        const std::string firstname = co_await api.get_user_firstname();
        const std::string lastname  = co_await api.get_user_lastname();

        if (!firstname.empty() || !lastname.empty())
        {
          user.set_firstname(firstname);
          user.set_lastname(lastname);
          Super::database.save(user);
        }
      }
      co_return ;
    }

    // Ends the session at the provider too, when it offers to: without this, the
    // next visit to the sign-in page could sign the user back in.
    boost::asio::awaitable<void> logout()
    {
      std::string destination = "/";

      if constexpr (std::is_base_of_v<Crails::OAuth::OpenIdConnect, API>)
      {
        const Crails::OAuth::Settings config = settings();
        API api(config);

        try
        {
          const std::string& callback = config.redirect_url;
          const std::size_t scheme    = callback.find("://");
          const std::size_t slash     = scheme == std::string::npos ? std::string::npos : callback.find('/', scheme + 3);

          co_await api.prepare_endpoints();
          if (slash != std::string::npos)
            destination = api.get_logout_url(callback.substr(0, slash + 1));
        }
        catch (const Crails::OAuth::Error& error)
        {
          Crails::logger << Crails::Logger::Error << error.what() << Crails::Logger::endl;
        }
      }
      Super::redirect_to(destination);
      co_return ;
    }

  protected:
    void sign_in(std::shared_ptr<UserModel> user) override
    {
      Super::sign_in(user);
      Super::session["auth_provider"] = provider->name;
    }

  private:
    const AuthProvider* provider = nullptr;
  };
}
