_This project has been created as part of the 42 curriculum by `ikawamuk`,
`kokurita`, and `tkisaku`, members of the team "プロトコル飲酒.com"_

# webserv

- [webserv](#webserv)
  - [Description](#description)
  - [Instructions](#instructions)
    - [Requirements](#requirements)
    - [Build](#build)
    - [Run](#run)
    - [Example](#example)
    - [Clean](#clean)
  - [Configuration File](#configuration-file)
  - [Resources](#resources)
    - [HTTP &amp; Networking](#http--networking)
    - [AI Usage](#ai-usage)

Created by [gh-md-toc](https://github.com/ekalinin/github-markdown-toc.go)

## Description

## Instructions

### Requirements

### Build

```bash
make
```

### Run

```bash
./webserv [configuration file]
```

### Example

```bash
./webserv conf/default.conf
```

### Clean

```bash
make clean   # remove object files
make fclean  # remove object files and binary
make re      # full rebuild
```

## Specification

### Configuration File

### HTTP

## Resources

### HTTP & Networking

- [RFC 9110 — HTTP Semantics](https://www.rfc-editor.org/rfc/rfc9110)
- [RFC 9112 — HTTP/1.1](https://www.rfc-editor.org/rfc/rfc9112)
- [RFC 3986 — URI Syntax](https://www.rfc-editor.org/rfc/rfc3986)
- [RFC 3875 — CGI/1.1](https://www.rfc-editor.org/rfc/rfc3875)
- [nginx source (reference implementation)](https://github.com/nginx/nginx)

### AI Usage

AI (Claude by Anthropic) was used in the following ways during this project:

- **Design discussion**: HTTP parsing state machine design, class interface
  review (`HttpRequest`, `HttpResponse`, `ClientConnection`, etc.)
- **RFC interpretation**: clarifying ambiguous spec wording and comparing with
  nginx behaviour
- **Test design**: GTest-based test structure for the HTTP parser
  (character-by-character feed testing)
- **Debugging**: fd lifecycle analysis, CGI environment variable setup, chunked
  transfer decoding

All AI-generated content was reviewed, understood, and validated before being
incorporated into the project.
