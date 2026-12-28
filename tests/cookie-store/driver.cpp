#include <crails/session_store/cookie_store.hpp>
#include <crails/context.hpp>
#include <crails/server.hpp>

#undef NDEBUG
#include <cassert>

using namespace std;
using namespace Crails;

struct TestServer : public Server
{
  SINGLETON_IMPLEMENTATION(TestServer, Server)
public:
  TestServer() {}
};

static const string password("4GS3s2ngF_ui_n6i2yglNito1PPTjggoSf1lo0ZaWWVTZerRgb");
static const string salt("wBVoCHAZ");

// Runs one request on a new store, and returns the Set-Cookie header ("" if none)
static string run_request(const string& received, function<void(Data)> action, bool load = true)
{
  HttpRequest request;

  if (!received.empty())
    request.set(HttpHeader::cookie, received);

  auto        connection = make_shared<Connection>(Server::singleton::require(), request);
  auto        context    = make_shared<Context>(Server::singleton::require(), *connection);
  CookieStore store(password, salt);

  if (load)
    store.load(request);
  action(store.to_data());
  store.finalize(context->response);

  auto it = context->response.get_raw_response().find(HttpHeader::set_cookie);

  return it == context->response.get_raw_response().end() ? string() : string(it->value());
}

int main()
{
  SingletonInstantiator<TestServer> server;
  SingletonInstantiator<CookieStore::Factory> sessions;
  const string expired = "crails=;path=/;Max-Age=0";
  auto nothing = [](Data) {};

  // Nothing to store: no cookie
  assert(run_request("", nothing) == "");

  const string header = run_request("", [](Data session) { session["user"] = 1; session["a"]["b"] = 2; });
  const string cookie = header.substr(0, header.find(';'));
  assert(cookie.rfind("crails=", 0) == 0);

  // The session is kept as long as it holds something
  assert(run_request(cookie, [](Data session) { assert(session["user"].as<int>() == 1); }) != expired);

  // Emptying it, at once or key by key, expires the cookie
  assert(run_request(cookie, [](Data session) { session.destroy(); assert(session.count() == 0); }) == expired);
  assert(run_request(cookie, [](Data session) { session["user"].destroy(); session["a"].destroy(); }) == expired);

  // A cookie which was not read is never expired
  assert(run_request(cookie, nothing, false) == "");
  assert(run_request("crails=unreadable", nothing) == "");
  assert(run_request("other=1", nothing) == "");

  // Cookies set by others on the same response are kept
  {
    HttpRequest request;
    auto        connection = make_shared<Connection>(Server::singleton::require(), request);
    auto        context    = make_shared<Context>(Server::singleton::require(), *connection);
    CookieStore store(password, salt);

    context->response.add_header(HttpHeader::set_cookie, "other=1");
    store.to_data()["user"] = 1;
    store.finalize(context->response);
    assert(context->response.get_raw_response().count(HttpHeader::set_cookie) == 2);
  }

  return 0;
}
