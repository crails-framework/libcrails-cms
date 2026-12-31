#pragma once
#include <crails/oauth/api.hpp>
#include <crails/utils/singleton.hpp>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "models/user.hpp"

namespace Crails::Cms
{
  /*
   * A service through which users can sign in, besides their password.
   * Declare the ones your application offers along with their controller:
   *
   *   using GoogleSignin = Crails::Cms::OAuthController<UserTraits, ApplicationController, Crails::OAuth::Google>;
   *
   *   cms_routes.register_auth_provider<GoogleSignin>(router, {"google", "Google", google_settings});
   *
   * Accounts are matched by email address: only register providers which you
   * trust to verify the addresses they give.
   */
  struct AuthProvider
  {
    std::string name;  // its routes are under /auth/<name>
    std::string label; // text of the link on the sign-in form
    std::function<Crails::OAuth::Settings()> settings;
    // Role of the accounts created for unknown users. When empty, only existing
    // accounts can sign in. The first account of a new site is an administrator.
    std::optional<UserRole> new_account_role;

    std::string path() const { return "/auth/" + name; }
  };

  class AuthProviders
  {
    SINGLETON(AuthProviders)
  public:
    static AuthProviders& instance();

    void add(AuthProvider);
    // To be called once the providers are registered: without any, nobody could sign in
    void disable_password_signin();

    bool password_signin_enabled() const { return password_signin; }
    const std::vector<AuthProvider>& list() const { return providers; }
    const AuthProvider* find(const std::string& name) const;
    // The first provider which creates accounts, or nullptr
    const AuthProvider* account_creator() const;

  private:
    std::vector<AuthProvider> providers;
    bool                      password_signin = true;
  };

  /*
   * An OpenID Connect provider (Keycloak...) named "oidc", read from the
   * environment. Empty unless OIDC_ISSUER is set.
   *
   *   OIDC_ISSUER           https://auth.example.com/realms/cloud
   *   OIDC_CLIENT_ID
   *   OIDC_CLIENT_SECRET
   *   OIDC_REDIRECT_URL     https://www.example.com/auth/oidc/callback
   *   OIDC_EMAIL_CLAIM      claim holding the address of the account (default: email)
   *   OIDC_DEFAULT_ROLE     role of new accounts: editor, author, member, visitor or admin.
   *                         Unset: no account gets created.
   *   OIDC_LABEL            text of the sign-in link (default: SSO)
   *   OIDC_PASSWORD_SIGNIN  set to 1 to keep password sign-in, which is otherwise disabled
   */
  std::optional<AuthProvider> oidc_provider_from_environment();
}
