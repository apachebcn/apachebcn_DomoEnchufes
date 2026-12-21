/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */
window.BASE_HEADER_TEMPLATE = "" +
  "<div class='webserver-brand'>WEBSERVER DOMOENCHUFES</div>" +
  "<nav class='navbar navbar-expand-md navbar-dark custom-nav'>" +
  "  <span class='navbar-brand d-md-none page-title-mobile'>{{TITLE}}</span>" +
  "  <button class='navbar-toggler' type='button' data-toggle='collapse' " +
  "    data-target='#mainNavbar' aria-controls='mainNavbar' " +
  "    aria-expanded='false' aria-label='Toggle navigation'>" +
  "    <span class='navbar-toggler-icon'></span>" +
  "  </button>" +
  "  <div class='collapse navbar-collapse' id='mainNavbar'>" +
  "    <ul class='navbar-nav mr-auto flex-wrap'>" +
  "      <li class='nav-item'><a id='btn_home' class='SL nav-link nolink' href='/'>HOME</a></li>" +
  "      <li class='nav-item'><a id='btn_config_buttons' class='SL nav-link nolink' href='/config_buttons'>BOTONES</a></li>" +
  "      <li class='nav-item dropdown'>" +
  "        <a class='nav-link dropdown-toggle' href='#' id='navTools' " +
  "          role='button' data-toggle='dropdown' aria-haspopup='true' " +
  "          aria-expanded='false'>SISTEMA</a>" +
  "        <div class='dropdown-menu' aria-labelledby='navTools'>" +
  "          <a id='btn_config_network' class='SL dropdown-item' href='/config_network'>RED</a>" +
  "          <a id='btn_config_security' class='SL dropdown-item' href='/config_security'>SEGURIDAD</a>" +
  "          <a id='btn_config_log' class='SL dropdown-item' href='/config_debug'>DEBUG</a>" +
  "          <a id='btn_config_firmware' class='SL dropdown-item' href='/config_firmware'>FIRMWARE</a>" +
  "          <a id='btn_config_test' class='SL dropdown-item' href='/config_test'>TESTS HARDWARE</a>" +
  "          <a id='btn_config_info' class='SL dropdown-item' href='/config_info'>INFORMACIÓN</a>" +
  "        </div>" +
  "      </li>" +
  "    </ul>" +
  "    <ul class='navbar-nav ml-auto'>" +
  "      <li class='nav-item'>" +
  "        <a class='SL btn-action btn-sm nav-link text-white px-3 logout-btn' " +
  "          id='btn_logout' href='/logout'>" +
  "				<span style='font-size: 20px; vertical-align: middle;'>&#9211; Salir</span>"
  "			</a>" +
  "      </li>" +
  "    </ul>" +
  "  </div>" +
  "</nav>" +
  "<div class='page-title-desktop d-none d-md-block'>ENCHUFES WEBSERVER - {{TITLE}}</div>" +
  "<div id='flash-message.success' class='flash-message success display-{{DISPLAY_OK}}'>{{FLASH_OK}}</div>" +
  "<div id='flash-message.error' class='flash-message error display-{{DISPLAY_ERROR}}'>{{FLASH_ERROR}}</div>";
