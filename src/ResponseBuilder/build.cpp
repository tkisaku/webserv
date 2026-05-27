#include "ResponseBuilder.hpp"
#include "HTTPError.hpp"

namespace
{
	LocationConf *detect_loation(Config const& conf, int port, std::string const& req_path){ (void) conf; (void ) port; (void ) req_path; return NULL;}
	std::string detect_file_path(LocationConf* location, std::string const& req_path){(void) location; (void) req_path; return "/dummy";}
	bool	is_redirect(const LocationConf& location) { return (location.redirect().is_set()); }
}

void ResponseBuilder::build(HTTPRequest const& req , Config const& conf, int port)
{
	step_ = BI_COMPLETE; // TODO: delete this. this is for temporary to test right now 
	location_ = detect_loation(conf, port, req.path);
	if(is_redirect(*location_)) return ResponseBuilder::build_redirect(*location_);
	file_path_ = detect_file_path(location_, req.path); //filePath正規化
	//filepathがlocationの範囲外に出ていないかチェック
	// if(isoutof_range(file_path, location))
	// throw HTTPError();
	//メゾットが存在するかチェック
	if(req.method == "GET") return get_handler(req);
	if(req.method == "POST") return post_handler(req);
	if(req.method == "DELETE") return delete_handler(req);
	throw HTTPError(SC_INTERNAL_SERVER_ERROR); //これはコンフィグで弾いて置くべきなので基本ありえない
}

void ResponseBuilder::get_handler(HTTPRequest const& req) //ディレクトリ、ファイル（静的、CGI）
{
	//if(ディレクトリなら)retu
	(void) req;
}

void ResponseBuilder::post_handler(HTTPRequest const& req)//ディレクトリ、ファイル(CGI)
{

	(void) req;
}

void ResponseBuilder::delete_handler(HTTPRequest const& req)//ファイル
{

	(void) req;
}

void ResponseBuilder::build_redirect(const LocationConf& location)
{
	res_.status_code = location.redirect().code();
	res_.headers.push_back("Location: "+ location.redirect().url());
}

