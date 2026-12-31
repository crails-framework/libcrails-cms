#include "auth_providers.hpp"
#include <crails/getenv.hpp>
#include <crails/utils/backtrace.hpp>

using namespace std;

namespace Crails::Cms
{
  AuthProviders& AuthProviders::instance()
  {
    static const bool initialized = (singleton::get() || (singleton::initialize(), true));

    static_cast<void>(initialized);
    return singleton::require();
  }

  void AuthProviders::add(AuthProvider provider)
  {
    if (provider.name.empty() || provider.name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-_") != string::npos)
      throw boost_ext::invalid_argument("invalid authentication provider name: `" + provider.name + '`');
    if (!provider.settings)
      throw boost_ext::invalid_argument("authentication provider `" + provider.name + "` has no settings");
    if (find(provider.name))
      throw boost_ext::invalid_argument("authentication provider `" + provider.name + "` is already registered");
    providers.push_back(move(provider));
  }

  void AuthProviders::disable_password_signin()
  {
    if (providers.empty())
      throw boost_ext::logic_error("password sign-in can't be disabled before an authentication provider is registered");
    password_signin = false;
  }

  const AuthProvider* AuthProviders::find(const string& name) const
  {
    for (const AuthProvider& provider : providers)
    {
      if (provider.name == name)
        return &provider;
    }
    return nullptr;
  }

  const AuthProvider* AuthProviders::account_creator() const
  {
    for (const AuthProvider& provider : providers)
    {
      if (provider.new_account_role)
        return &provider;
    }
    return nullptr;
  }

  static UserRole role_from_name(const string& value)
  {
    if (value == "admin")   return AdminRole;
    if (value == "editor")  return EditorRole;
    if (value == "author")  return AuthorRole;
    if (value == "member")  return MemberRole;
    if (value == "visitor") return VisitorRole;
    throw boost_ext::invalid_argument("OIDC_DEFAULT_ROLE: unknown role `" + value + '`');
  }

  optional<AuthProvider> oidc_provider_from_environment()
  {
    if (Crails::getenv("OIDC_ISSUER").empty())
      return {};
    const string role = Crails::getenv("OIDC_DEFAULT_ROLE");
    AuthProvider provider;

    provider.name     = "oidc";
    provider.label    = Crails::getenv("OIDC_LABEL", "SSO");
    provider.settings = []()
    {
      return Crails::OAuth::Settings()
        .with_issuer(Crails::getenv("OIDC_ISSUER"))
        .with_id(Crails::getenv("OIDC_CLIENT_ID"))
        .with_secret(Crails::getenv("OIDC_CLIENT_SECRET"))
        .with_redirect_url(Crails::getenv("OIDC_REDIRECT_URL"))
        .with_email_claim(Crails::getenv("OIDC_EMAIL_CLAIM", "email"));
    };
    if (!role.empty())
      provider.new_account_role = role_from_name(role);
    return provider;
  }
}
