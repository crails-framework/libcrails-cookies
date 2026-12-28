#include "cookie_store.hpp"

using namespace std;
using namespace Crails;

CookieStore::CookieStore(const string& password, const string& salt) :
  cookies(password, salt)
{
}

void CookieStore::load(const HttpRequest& request)
{
  auto cookie_header = request.find(HttpHeader::cookie);

  if (cookie_header != request.end())
    loaded = cookies.unserialize(std::string(cookie_header->value()));
}

void CookieStore::finalize(BuildingResponse& response)
{
  if (cookies.as_data().count() > 0)
    response.add_header(HttpHeader::set_cookie, cookies.serialize());
  else if (loaded) // the session was emptied: never expire a cookie we have not read
    response.add_header(HttpHeader::set_cookie, "crails=;path=/;Max-Age=0");
}

Data CookieStore::to_data(void)
{
  return (cookies.as_data());
}

const Data CookieStore::to_data(void) const
{
  return (cookies.as_data());
}
