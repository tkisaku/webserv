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


is_uploadmemo

/// /fire.txt
// ディレクトリの有無　権限があるかどうか && 設定されているかどうか -> is_upload
// 処理をする -> build_upload <- こいつは処理のruntime_errorだけ気にするよ

// 
// 1: build_upload,upload()実際にできるか？
// 2: 元ファイルのopen、ファイルの書き込み、作成処理が実際にできるか→実際にfileをアップロードしている瞬間？

//uploadstore,uploadstore + req.pathが有効か(ディレクトリとして存在するか、権限があるか) -> SC_CONFLICT, SC_FORBITTEN

// ユーザーのリクエストが正しいかどうか
// localhost:8080/uploads
// localhost:8080/uploads/fire

// path: /uploads/fire/debug

// - server運用、運用が作ったドキュメントを呼んだ人、ユーザーが触るアプリケーション　→　serverの内部を知っている人
// 	- /userはここに送ればアップロードできるよ！！
//  - /uploads/sub/ディレクトリは無いよ <- 認知していない
//  - /uploads/ <- 可能だけど、基本ユーザ(curl)はそんなの思いつかないから送らない
//  - /uploads/fire/ <- 可能だけど、基本ユーザ(curl)はそんなの思いつかないから送らない