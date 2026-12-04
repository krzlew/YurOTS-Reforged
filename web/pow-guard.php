<?php
// Normal mode only (web/entrypoint.sh): runs before every MyAAC request.
//
// Proof of work before an account is created: the sign-up form gets a challenge,
// signed with a key only this site knows and bound to the visitor's IP. The
// browser looks for a nonce whose SHA-256 of "challenge:nonce" starts with
// OTS_WEB_POW_BITS zero bits (default 20, about a million tries: a second or two
// in a browser). Each spammed account costs that much work, on top of MyAAC's
// limit of one account per IP every few minutes. No third-party service.
if (PHP_SAPI === 'cli') {
	return;
}

const YUROTS_POW_TTL = 900;	// seconds a challenge stays valid

function yurots_pow_key(): string
{
	static $key = null;
	return $key ??= trim((string) @file_get_contents('/config/pow.key'));
}

function yurots_pow_bits(): int
{
	$bits = (int) (getenv('OTS_WEB_POW_BITS') ?: 20);
	return max(8, min(28, $bits));
}

function yurots_pow_mac(string $time, string $random): string
{
	return substr(hash_hmac('sha256', "$time.$random." . ($_SERVER['REMOTE_ADDR'] ?? ''), yurots_pow_key()), 0, 32);
}

function yurots_pow_challenge(): string
{
	$time = (string) time();
	$random = bin2hex(random_bytes(8));
	return "$time.$random." . yurots_pow_mac($time, $random);
}

function yurots_pow_valid($challenge, $nonce): bool
{
	if (!is_string($challenge) || !is_string($nonce) || !preg_match('/^\d{1,12}$/', $nonce)) {
		return false;
	}
	$parts = explode('.', $challenge);
	if (count($parts) !== 3 || !ctype_digit($parts[0]) || yurots_pow_key() === '') {
		return false;
	}
	[$time, $random, $mac] = $parts;
	$age = time() - (int) $time;
	if ($age < -60 || $age > YUROTS_POW_TTL || !hash_equals(yurots_pow_mac($time, $random), $mac)) {
		return false;
	}
	$hash = hash('sha256', "$challenge:$nonce", true);
	$bits = yurots_pow_bits();
	for ($i = 0; $bits > 0; $i++, $bits -= 8) {
		$mask = $bits >= 8 ? 0xFF : (0xFF << (8 - $bits)) & 0xFF;
		if ((ord($hash[$i]) & $mask) !== 0) {
			return false;
		}
	}
	return true;
}

// Is this a sign-up? The sign-up page in any spelling MyAAC accepts (path,
// ?subtopic=, ?p= from the query, form or cookies; decoded, any case), or any
// form that carries the sign-up's password_confirm field.
function yurots_is_signup(): bool
{
	if (isset($_POST['password_confirm'])) {
		return true;
	}
	$route = strtolower(rawurldecode((string) parse_url($_SERVER['REQUEST_URI'] ?? '', PHP_URL_PATH)));
	foreach ([$_GET, $_POST, $_COOKIE, $_REQUEST] as $source) {
		foreach (['subtopic', 'p'] as $key) {
			if (isset($source[$key]) && is_string($source[$key])) {
				$route .= ' ' . strtolower(trim($source[$key]));
			}
		}
	}
	return (bool) preg_match('~(^|[/ ])(index\.php/)?(account/create|createaccount)(/|$| )~', $route);
}

if (($_SERVER['REQUEST_METHOD'] ?? 'GET') === 'POST' && yurots_is_signup()
	&& !yurots_pow_valid($_POST['pow_challenge'] ?? null, $_POST['pow_nonce'] ?? null)) {
	http_response_code(400);
	header('Content-Type: text/html; charset=utf-8');
	exit('<!doctype html><meta charset="utf-8"><title>Please try again</title>'
		. '<p>The anti-spam check did not finish or has expired. Go back, reload the page and send the form again'
		. ' (it needs JavaScript and takes a second or two).</p><p><a href="/">Back to the website</a></p>');
}

// Add the challenge and the solver to every page that shows the sign-up form.
ob_start(function (string $html): string {
	if (!str_contains($html, 'name="password_confirm"') || !str_contains($html, '</body>')) {
		return $html;
	}
	$config = json_encode(['challenge' => yurots_pow_challenge(), 'bits' => yurots_pow_bits()]);
	$script = '<script>window.YUROTS_POW = ' . $config . ";\n" . file_get_contents(__DIR__ . '/pow-solver.js') . '</script>';
	$at = strrpos($html, '</body>');
	return substr($html, 0, $at) . $script . substr($html, $at);
});
