
/*
comnine this file to ResponseBuilder.cpp
*/

#include "ResponseBuilder.hpp"
#include "HTTPError.hpp"

template<typename T>
std::string num_to_str(T);

namespace
{
    void    handle_timeout_error(HTTPResponse& res, const TimeoutError& e)
    {
        if (dynamic_cast<const ClientTimeoutError*>(&e))
            res.status_code = SC_REQUEST_TIMEOUT;
        else if (dynamic_cast<const ServerTimeoutError*>(&e))
            res.status_code = SC_GATEWAY_TIMEOUT;
        else
            throw std::logic_error("unknown timeout error");
        return ;
    }

    void    build_http_error(HTTPResponse& res, const std::map<int, std::string>& error_pages)
    {
        res.headers.push_back("Connection: close");
        std::map<int, std::string>::const_iterator it = error_pages.find(res.status_code);
        if (it == error_pages.end())
        {
			static const std::string DEFAULT_ERROR_RESPONSE_BODY = "HTTPprotcol something went wrong \r\n webserv by Protocoholl.com \r\n";
            res.body = std::string(DEFAULT_ERROR_RESPONSE_BODY); // TmpFileが文字列を受け取るメソッド用意してくれますように！
            res.headers.push_back("Content-Length: " + num_to_str<std::size_t>(res.body.length()));
            return ;
        }
        res.body = it->second; // it->secondはファイル名なのでres.bodyがファイル名をもつならこっちもこれでOK
        res.headers.push_back("Content-Length: " + num_to_str<std::size_t>(res.body.length()));
        return ;
    }
}

void    ResponseBuilder::build_error(const std::map<int, std::string>& error_pages, const ProtcolError& e)
{
    if (dynamic_cast<const TimeoutError*>(&e)) 
        handle_timeout_error(res_, dynamic_cast<const TimeoutError&>(e));
    else if (dynamic_cast<const HTTPError*>(&e))
        res_.status_code = dynamic_cast<const HTTPError&>(e).status_code();
    else
        throw std::logic_error("unknown Protcol Error throwed");
    build_http_error(res_, error_pages);
}
