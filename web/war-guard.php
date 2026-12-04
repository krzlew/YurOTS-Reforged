<?php
// War mode only (web/entrypoint.sh): runs before every MyAAC request.
if (PHP_SAPI === 'cli') {
	return;
}

// Account 1 is public: never log it in on the website. MyAAC takes a login
// (account_login) on any page.
$login = $_POST['account_login'] ?? $_GET['account_login'] ?? null;
if ($login !== null && preg_match('/^\s*0*1\s*$/', (string) $login)) {
	http_response_code(403);
	exit('The public account cannot log in to the website.');
}

// Pages the site does not offer in war mode, in every way MyAAC reads a page
// name: the path (/account/create, /index.php/account/create) and the old
// ?subtopic= and ?p= parameters, after decoding, in any case.
$route = strtolower(rawurldecode((string) parse_url($_SERVER['REQUEST_URI'] ?? '', PHP_URL_PATH)));
foreach (['subtopic', 'p'] as $key) {
	if (isset($_GET[$key]) && is_string($_GET[$key])) {
		$route .= ' ' . strtolower(trim($_GET[$key]));
	}
}
if (preg_match('~(^|[/ ])(account|accountmanagement|createaccount|lostaccount|characters/create|houses|guilds|highscores|last-kills|killstatistics|forum)(/|$| )~', $route)
	&& !str_starts_with($route, '/admin')) {
	header('Location: /', true, 302);
	exit;
}
