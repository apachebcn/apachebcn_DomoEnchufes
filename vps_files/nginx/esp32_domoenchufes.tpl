#=========================================================================#
# Proxy template: domoenchufes.pedroreinarojas.com (HTTP)                  #
# Sirve /assets/ y /ota/ desde disco con revalidacion obligatoria.        #
#=========================================================================#

server {
	listen      %ip%:%proxy_port%;
	server_name %domain_idn% %alias_idn%;
	error_log   /var/log/%web_system%/domains/%domain%.error.log error;

	include %home%/%user%/conf/web/%domain%/nginx.forcessl.conf*;

	location ~ /\.(?!well-known\/|file) {
		deny all;
		return 404;
	}

	# Compatibilidad con firmwares antiguos: los css/js estaban sueltos en
	# /assets/ (p.ej. /assets/base.css) y ahora viven en /assets/css/ y
	# /assets/js/. Se redirigen conservando el ?v=<version>.
	# OJO: el location de /assets/ NO puede llevar "^~", porque eso anularia
	# estas regex (va como prefijo normal y las regex tienen prioridad).
	location ~ ^/assets/(?<legacy_css>[^/]+\.css)$ {
		access_log off;
		return 301 /assets/css/$legacy_css$is_args$args;
	}

	location ~ ^/assets/(?<legacy_js>[^/]+\.js)$ {
		access_log off;
		return 301 /assets/js/$legacy_js$is_args$args;
	}

	# Assets del webserver ESP32 (css/js servidos desde el VPS).
	# no-cache => el navegador revalida siempre con ETag/Last-Modified y recibe 304
	# si no ha cambiado. NUNCA usar "expires max" aqui: deja a los ESP32 de los
	# usuarios con el css/js viejo cacheado durante anios.
	location /assets/ {
		root        %sdocroot%;
		access_log  off;
		try_files   $uri @fallback;
		open_file_cache off;
		add_header  Cache-Control "no-cache, must-revalidate" always;
	}

	# Firmware OTA: nunca cachear
	location ^~ /ota/ {
		root        %sdocroot%;
		access_log  off;
		try_files   $uri @fallback;
		open_file_cache off;
		add_header  Cache-Control "no-store, no-cache, must-revalidate" always;
	}

	location / {
		proxy_pass http://%ip%:%web_port%;

		# Resto de estaticos servidos por nginx desde disco, tambien con revalidacion
		location ~* ^.+\.(%proxy_extentions%)$ {
			try_files   $uri @fallback;
			open_file_cache off;
			root        %sdocroot%;
			access_log  off;
			add_header  Cache-Control "no-cache, must-revalidate" always;
		}
	}

	location @fallback {
		proxy_pass http://%ip%:%web_port%;
	}

	location /error/ {
		alias %home%/%user%/web/%domain%/document_errors/;
	}

	include %home%/%user%/conf/web/%domain%/nginx.conf_*;
}
