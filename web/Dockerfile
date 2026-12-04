# syntax=docker/dockerfile:1
# MyAAC (https://github.com/slawkens/myaac, develop branch) as the YurOTS website.
# Build context: the repository root (the item list comes from ots/docs/items.tsv).

ARG MYAAC_COMMIT=ee2701ccde72dfac43f65757ec02b0dba1e2b22f

FROM docker.io/node:24-trixie-slim AS npm
ARG MYAAC_COMMIT
ADD https://github.com/slawkens/myaac.git#${MYAAC_COMMIT} /myaac
WORKDIR /myaac
RUN mv .htaccess.dist .htaccess && npm install --no-audit --no-fund

FROM docker.io/php:8.4-apache-trixie
RUN mv "$PHP_INI_DIR/php.ini-production" "$PHP_INI_DIR/php.ini" \
    && apt-get update -yq && apt-get install -yq --no-install-recommends libpng-dev libzip-dev unzip \
    && rm -rf /var/lib/apt/lists/* \
    && a2enmod rewrite && docker-php-ext-install gd pdo_mysql zip
WORKDIR /var/www/html
COPY --from=npm --chown=www-data:www-data /myaac .
COPY web/patch_myaac.php /tmp/patch_myaac.php
RUN php /tmp/patch_myaac.php && php -l system/functions.php && rm /tmp/patch_myaac.php
COPY --from=docker.io/composer:2 /usr/bin/composer /usr/bin/composer
RUN composer install --no-dev --no-interaction --no-progress \
    && rm -f install/ip.txt \
    && chown -R www-data:www-data vendor

# The "server directory" MyAAC reads: config.lua (written by the entrypoint from
# the environment), vocations, groups and the item names of YurOTS.
COPY web/server /srv/yurots
COPY ots/docs/items.tsv /tmp/items.tsv
RUN mkdir -p /srv/yurots/data/items \
    && awk -F'\t' 'NR > 1 && $4 != "" { \
            name = $4; gsub(/&/, "\\&amp;", name); gsub(/</, "\\&lt;", name); gsub(/"/, "\\&quot;", name); \
            printf "\t<item id=\"%s\" name=\"%s\"/>\n", $1, name }' /tmp/items.tsv \
       | { echo '<?xml version="1.0" encoding="UTF-8"?>'; echo '<items>'; cat; echo '</items>'; } \
       > /srv/yurots/data/items/items.xml \
    && rm /tmp/items.tsv \
    && mkdir -p /config && chown www-data:www-data /config /srv/yurots

ENV MYAAC_CONFIG_DIR=/config \
    MYAAC_INSTALL_SERVER_PATH=/srv/yurots
# guards the entrypoint installs: war mode, or the sign-up proof of work
COPY web/war-guard.php web/pow-guard.php web/pow-solver.js /usr/local/share/yurots/
COPY --chmod=755 web/entrypoint.sh /usr/local/bin/yurots-web-entrypoint
VOLUME ["/config"]
ENTRYPOINT ["yurots-web-entrypoint"]
CMD ["apache2-foreground"]
