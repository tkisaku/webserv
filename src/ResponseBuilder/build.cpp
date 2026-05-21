#include "ResponseBuilder.hpp"
#include "HTTPError.hpp"

namespace
{
	LocationConf *detect_loation(Config const& conf, int port, std::string const& req_path){}
	std::string detect_file_path(LocationConf* location, std::string const& req_path){}
}

void ResponseBuilder::build(HTTPRequest const& req , Config const& conf, int port)
{
	location_ = detect_loation(conf, port, req.path);
	//if(is_redirect)return ResBuilder::build_redirect(location)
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
}

void ResponseBuilder::post_handler(HTTPRequest const& req)//ディレクトリ、ファイル(CGI)
{

}

void ResponseBuilder::delete_handler(HTTPRequest const& req)//ファイル
{

}
