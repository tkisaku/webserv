#ifndef COFIG_HPP__
#define COFIG_HPP__
#include <map>
#include <vector>
class JsonObject{};
class JsonString{};
class Location {};
class DirPath{};
class FilePath{};
class Extension{};
class StatusCode{};
class Address{};
class Listen{};

class Method {
public:
  Method(const JsonString &string);

private:
  enum Type { GET, POST, DELETE } method_type_;
};

class NomalLocation : public Location {
public:
  NomalLocation(const JsonObject &obj);

private:
  std::vector<Method> methods_;
  DirPath root_;
  FilePath *index_path_;
  DirPath *upload_store_;
  std::map<Extension, FilePath> *cgi_;
};


class RedirectLocation : public Location {
public:
  RedirectLocation(const JsonObject &obj);

private:
  StatusCode code_;
  Address url_;
};

class Server {
public:
  Server(const JsonObject &obj);

private:
  std::vector<Listen> listens_;
  std::size_t client_max_body_size_;
  std::map<StatusCode, FilePath> error_pages_;
  std::vector<Location> locations_;
};

class Config {
public:
  Config(const JsonObject &obj);

private:
  std::vector<Server> servers_;
};

#endif
