<div align="center">
  <img src="asset/server_icon.png" alt="webserv logo" width="200">

# webserv

**A HTTP/1.0 server written in C++98 — built for the 42 network curriculum**

[![42 Tokyo](https://img.shields.io/badge/42-Tokyo-000000?style=flat-square&logo=42)](https://42tokyo.jp/)
[![Language](https://img.shields.io/badge/language-C%2B%2B98-blue?style=flat-square)](https://en.cppreference.com/w/cpp/98)
[![Standard](https://img.shields.io/badge/HTTP-RFC%209112-orange?style=flat-square)](https://www.rfc-editor.org/rfc/rfc9112)

_This project has been created as part of the 42 curriculum by
[`ikawamuk`](https://profile-v3.intra.42.fr/users/ikawamuk),
[`kokurita`](https://profile-v3.intra.42.fr/users/kokurita), and
[`tkisaku`](https://profile-v3.intra.42.fr/users/tkisaku) — team
**プロトコル飲酒.com**_

</div>

---

- [Description](#description)
- [Instructions](#instructions)
  - [Requirements](#requirements)
    - [Compiler](#compiler)
    - [Other tools](#other-tools)
  - [Build](#build)
  - [Run](#run)
  - [Clean](#clean)
- [Known Limitations](#known-limitations)
- [Specification](#specification)
  - [Configuration File](#configuration-file)
  - [HTTP](#http)
- [Performance](#performance)
- [Resources](#resources)
  - [HTTP &amp; Networking](#http--networking)
  - [Implementation](#implementation)
  - [AI Usage](#ai-usage)

## Description

This project is a trace of learning and exploration within the 42 Network
journey, moved by curiosity, and guided by the question: what is a web server?

## Instructions

### Requirements

#### Compiler

You need the same environment as the 42 Tokyo desktop (clang 12):

```bash
$ clang --version
Ubuntu clang version 12.0.1-19ubuntu3
Target: x86_64-pc-linux-gnu
Thread model: posix
InstalledDir: /usr/bin
```

You can also reproduce the environment with [flake.nix](./flake.nix). See
[nixos.org](https://nixos.org/) for what Nix is.

#### Other tools

- `gnumake` — compilation
- `valgrind` — testing

### Build

```bash
make
```

### Run

```bash
./webserv [configuration file]
```

```bash
# Example
./webserv conf/Protocoholl.com.conf
```

```bash
# You can also set log level (DEBUG|INFO|WARN|ERROR|OFF)
LOG_LEVEL=DEBUG ./webserv conf/Protocoholl.com.conf
```

### Clean

```bash
make clean   # remove object files
make fclean  # remove object files and binary
make re      # full rebuild
```

## Known Limitations

- **Memory leak verification**: No critical runtime leaks are evident, as
  performance does not degrade under sustained load — but rigorous verification
  beyond this (all endpoints, edge cases, abnormal termination paths, etc.) has
  not yet been done
- **Code refactoring**: Naming conventions are consistent, and several long,
  hard-to-read functions/classes remain
- **Integration test automation**: Testing is currently mostly manual; automated
  integration tests in CI are not yet implemented

## Specification

### Configuration File

See [doc/Config.md](./doc/Config.md) for our configuration spec. (Written in
Japanese. Learn Japanese if you want to read.)

### HTTP

We basically support the `MUST` requirements from [RFC 1945][3].

Additional features:

- `Transfer-Encoding: chunked` support for general client compatibility
  (response is sent as `HTTP/1.0`)

## Performance

<details>
<summary>📊 Locust screenshots</summary>

![Statistics](asset/locust_stats.png) ![Charts](asset/locust_charts.png)

</details>

## Resources

- 42 Subject PDF(which is private resource)

### HTTP & Networking

- [1] [RFC 9110 — HTTP Semantics](https://www.rfc-editor.org/rfc/rfc9110)
- [2] [RFC 9112 — HTTP/1.1](https://www.rfc-editor.org/rfc/rfc9112)
- [3] [RFC 1945 — HTTP/1.0](https://datatracker.ietf.org/doc/html/rfc1945)
- [4] [RFC 3986 — URI Syntax](https://www.rfc-editor.org/rfc/rfc3986)
- [5]
  [RFC 3875 — CGI/1.1](https://tex2e.github.io/rfc-translater/html/rfc3875.html)
- [6]
  [HTTP Headers | MDN](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers)

### Implementation

- [7] [Nginx source code](https://github.com/nginx/nginx)
- [8] [Official Site of nginx](https://nginx.org/)
- [9]
  [TCP/IPソケットプログラミング　C言語編](https://shop.ohmsha.co.jp/shopdetail/000000001657/)

### AI Usage

AI (Claude by Anthropic, ChatGPT, and Gemini) was used in the following ways
during this project:

- **Design discussion**: HTTP parsing state machine design, class interface
  review (`HttpRequest`, `HttpResponse`, `Connection`, etc.)
- **RFC interpretation**: clarifying ambiguous spec wording and comparing with
  nginx behaviour
- **Test design**: GTest-based test structure for the HTTP parser
  (character-by-character feed testing)
- **Debugging**: fd lifecycle analysis, CGI environment variable setup, chunked
  transfer decoding

All AI-generated content was reviewed, understood, and validated before being
incorporated into the project.
