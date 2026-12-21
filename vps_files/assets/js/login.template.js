/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 *
 * Template de la página de login. El ESP32 lo sirve solo como referencia:
 * el HTML real vive aquí (vps_files/assets/js), igual que el resto de páginas.
 * {{ERROR}} se reemplaza desde login.js con el mensaje de error (o vacío).
 */
window.LOGIN_TEMPLATE = "" +
  "<div class='login-card'>" +
  "<img class='login-logo' src='{{LOGO}}' " +
  "  alt='Logo' onerror='this.style.display=\"none\"'>" +
  "<div class='login-title'>DomoEnchufes</div>" +
  "<form method='POST' action='/login'>" +
  "<input type='hidden' name='redirect' value='{{REDIRECT}}'>" +
  "<label for='user'>Usuario</label>" +
  "<input type='text' id='user' name='user' autocomplete='username' required autofocus>" +
  "<label for='pass'>Contraseña</label>" +
  "<input type='password' id='pass' name='pass' autocomplete='current-password' required>" +
  "<button type='submit' class='login-btn'>ENTRAR</button>" +
  "{{ERROR}}" +
  "</form>" +
  "</div>";
