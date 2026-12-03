<?php
// Patches MyAAC's encrypt(). Run at image build; fails if MyAAC's code has changed.
// - The hash type comes from config.lua (OTS_PASSWORD_TYPE). Unpatched, MyAAC's own
//   setting (core.database_hash, sha1 by default) overrides it.
// - Adds the type "pbkdf2". Must give the same result as hashPassword() in
//   ots/source/passwords.cpp. $str is salt + password; the salt is 10 characters.
$file = '/var/www/html/system/functions.php';
$code = file_get_contents($file);
$patches = [
	"\t\$encryptionType = \$config['database_encryption'];"
		=> "\t\$encryptionType = \$config['lua']['encryptionType'];",
	"\t\treturn hash(\$encryptionType, \$str);"
		=> "\t\tif(\$encryptionType === 'pbkdf2')\n"
		. "\t\t\treturn bin2hex(openssl_pbkdf2(\$str, substr(\$str, 0, 10), 32, 600000, 'sha256'));\n\n"
		. "\t\treturn hash(\$encryptionType, \$str);",
];
foreach ($patches as $old => $new) {
	if (substr_count($code, $old) !== 1) {
		fwrite(STDERR, "patch_myaac: encrypt() in MyAAC has changed, update this patch\n");
		exit(1);
	}
	$code = str_replace($old, $new, $code);
}
file_put_contents($file, $code);
