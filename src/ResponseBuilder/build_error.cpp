
/*
comnine this file to ResponseBuilder.cpp
*/

#include "ResponseBuilder.hpp"
#include "HTTPError.hpp"

namespace
{
    void    build_timeout_error(HTTPResponse& res, const TimeoutError& e)
    {
        if (dynamic_cast<const ClientTimeoutError*>(&e))
        {
            res.status_code = SC_REQUEST_TIMEOUT;
            res.body = "Client Timeout Error \r\n webserv by Protocoholl.com \r\n";
            res.headers.push_back("Content-Length: 54");
        }
        else if (dynamic_cast<const CGITimeoutError*>(&e))
        {
            res.status_code = SC_GATEWAY_TIMEOUT;
            res.body = "CGI Timeout Error \r\n webserv by Protocoholl.com \r\n";
            res.headers.push_back("Content-Length: 51");
        }
        res.headers.push_back("Connection: close");
        return ;
    }

    void    build_http_error(HTTPResponse& res, const  HTTPError& e)
    {
        res.status_code = e.status_code();
        res.headers.push_back("Connection: close");
        res.headers.push_back("Content-Length: 66");
        res.body = "HTTPprotcol something went wrong \r\n webserv by Protocoholl.com \r\n";
        return ;
    }
}

void    ResponseBuilder::build_error(const ProtcolError& e)
{
    
    try
    {
        build_timeout_error(res_, dynamic_cast<const TimeoutError&>(e));
        return ;
    }
    catch (const std::bad_cast&) {}
    try
    {
        build_http_error(res_, dynamic_cast<const HTTPError&>(e));
        return ;
    }    
    catch (const std::bad_cast&)
    {
        throw std::logic_error("unknown Protcol Error throwed");
    }
}
