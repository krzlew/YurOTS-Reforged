<?php
// War mode only (web/entrypoint.sh): runs before every MyAAC request.
if (PHP_SAPI === 'cli') {
	return;
}

// Account 1 is public: never log it in on the website. MyAAC takes a login
// (POST account_login) on any page and loads the account by (int) of the value,
// so compare the same way: "1abc", " +1" and "1.9" are all account 1.
foreach ([$_POST, $_GET, $_REQUEST] as $source) {
	$login = $source['account_login'] ?? null;
	if ($login !== null && (!is_string($login) || (int) $login === 1)) {
		http_response_code(403);
		exit('The public account cannot log in to the website.');
	}
}

// Pages the site does not offer in war mode, in every way MyAAC reads a page
// name: the path (/account/create, /index.php/account/create) and the old
// subtopic= and p= parameters, which its router takes from $_REQUEST (query,
// form and cookies), after decoding, in any case.
$route = strtolower(rawurldecode((string) parse_url($_SERVER['REQUEST_URI'] ?? '', PHP_URL_PATH)));
foreach ([$_GET, $_POST, $_COOKIE, $_REQUEST] as $source) {
	foreach (['subtopic', 'p'] as $key) {
		if (!isset($source[$key])) {
			continue;
		}
		if (!is_string($source[$key])) {	// MyAAC expects a name; refuse anything else
			http_response_code(400);
			exit;
		}
		$route .= ' ' . strtolower(trim($source[$key]));
	}
}
if (preg_match('~(^|[/ ])(account|accountmanagement|createaccount|lostaccount|characters/create|houses|guilds|highscores|last-kills|killstatistics|forum)(/|$| )~', $route)
	&& !str_starts_with($route, '/admin')) {
	header('Location: /', true, 302);
	exit;
}
