	- "index" GET
	- "upload_store" POST
	- "cgi" GET,POST

# リクエストハンドリング場合分け
## Location→redirect
## Location→root
|↓method/→real path|static file|CGI|directory|
|--|--|--|--|
|GET|o|o|index or auto index|
|POST|x|o|upload_store→o !upload_store→x 調べるよ|
|DELETE|o|-これは消せるよ|?調べるよ|

x→throw

/test/

upload_store: /uploaded
root: /test

/uploaded/fire.img