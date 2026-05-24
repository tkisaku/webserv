
#include  <ResponseBuilder.hpp>

void    build_redirect(HTTPResponse& res, const HTTPStatusCode code, const std::string& redirect_to)
{
    res.status_code = code;
    res.headers.push_back("Location: "+ redirect_to);
}
