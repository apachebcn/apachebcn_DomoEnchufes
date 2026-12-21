/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */

function configNetworkRender(model) {
    sb('btn_config_network');

    var data = model || {};
    var template = typeof window.CONFIG_NETWORK_TEMPLATE === 'string' ?
        window.CONFIG_NETWORK_TEMPLATE :
        '';

    if (!template) {
        renderPageContent("<div class='flash-message error flash-visible'>" +
            "No se pudo cargar config_network.template.js desde /assets.</div>");
        return;
    }

    var tokens = {
        C130: safeCfgVal(data.c130),
        C140: safeCfgVal(data.c140),
        C150: safeCfgVal(data.c150),
        C160: safeCfgVal(data.c160),
        C170: safeCfgVal(data.c170),
        C180: safeCfgVal(data.c180),
        C181: safeCfgVal(data.c181),
        C182: safeCfgVal(data.c182),
        C183: safeCfgVal(data.c183),
        C184: safeCfgVal(data.c184),
        C185: safeCfgVal(data.c185),
        TZ_SELECT: buildTzSelect(data.c183),
        NTP_STATUS: safeCfgVal(data.ntpStatus),
        NTP_TIME: data.ntpTime ? String(data.ntpTime) : '--',
        WI: formatMultiLine(data.wi)
    };

    var html = Object.keys(tokens).reduce(function(acc, key) {
        return acc.split('{{' + key + '}}').join(String(tokens[key]));
    }, template);

    renderPageContent(expandTemplateScripts(html));
}

// Zonas horarias de TODO el mundo, agrupadas por región. Índices idénticos a
// la tabla kTimezoneTable del firmware (main/ntp/ntp.cpp). 0 = España (default).
var NTP_TZ_PRESETS = [
    // Europa
    { v: '0',  g: 'Europa', label: 'España (Madrid) / Europa Central' },
    { v: '1',  g: 'Europa', label: 'Reino Unido / Irlanda' },
    { v: '2',  g: 'Europa', label: 'Portugal (Lisboa)' },
    { v: '3',  g: 'Europa', label: 'Islas Canarias (España)' },
    { v: '4',  g: 'Europa', label: 'Europa del Este (Atenas, Helsinki)' },
    { v: '5',  g: 'Europa', label: 'Ucrania (Kiev)' },
    { v: '6',  g: 'Europa', label: 'Turquía (Estambul)' },
    { v: '7',  g: 'Europa', label: 'Bielorrusia (Minsk)' },
    { v: '8',  g: 'Europa', label: 'Rusia - Moscú' },
    { v: '9',  g: 'Europa', label: 'Rusia - Kaliningrado' },
    { v: '10', g: 'Europa', label: 'Rusia - Samara' },
    { v: '11', g: 'Europa', label: 'Rusia - Ekaterimburgo' },
    { v: '12', g: 'Europa', label: 'Rusia - Omsk' },
    { v: '13', g: 'Europa', label: 'Rusia - Krasnoyarsk' },
    { v: '14', g: 'Europa', label: 'Rusia - Irkutsk' },
    { v: '15', g: 'Europa', label: 'Rusia - Yakutsk' },
    { v: '16', g: 'Europa', label: 'Rusia - Vladivostok' },
    { v: '17', g: 'Europa', label: 'Rusia - Magadán' },
    { v: '18', g: 'Europa', label: 'Rusia - Kamchatka' },
    // América del Norte
    { v: '19', g: 'América del Norte', label: 'EE.UU./Canadá Este (Nueva York, Toronto)' },
    { v: '20', g: 'América del Norte', label: 'EE.UU./Canadá Central (Chicago, Winnipeg)' },
    { v: '21', g: 'América del Norte', label: 'EE.UU./Canadá Montaña (Denver, Edmonton)' },
    { v: '22', g: 'América del Norte', label: 'EE.UU./Canadá Pacífico (Los Ángeles, Vancouver)' },
    { v: '23', g: 'América del Norte', label: 'Alaska (Anchorage)' },
    { v: '24', g: 'América del Norte', label: 'Hawái (Honolulu)' },
    { v: '25', g: 'América del Norte', label: 'Arizona (Phoenix, sin DST)' },
    { v: '26', g: 'América del Norte', label: 'Terranova (San Juan de Terranova)' },
    { v: '27', g: 'América del Norte', label: 'México (Ciudad de México, sin DST)' },
    // Centroamérica y Caribe
    { v: '28', g: 'Centroamérica y Caribe', label: 'Guatemala / Honduras / El Salvador' },
    { v: '29', g: 'Centroamérica y Caribe', label: 'Panamá / Costa Rica' },
    { v: '30', g: 'Centroamérica y Caribe', label: 'Cuba (La Habana)' },
    { v: '31', g: 'Centroamérica y Caribe', label: 'Jamaica' },
    { v: '32', g: 'Centroamérica y Caribe', label: 'Puerto Rico' },
    { v: '33', g: 'Centroamérica y Caribe', label: 'Rep. Dominicana' },
    // Sudamérica
    { v: '34', g: 'Sudamérica', label: 'Colombia (Bogotá)' },
    { v: '35', g: 'Sudamérica', label: 'Perú (Lima)' },
    { v: '36', g: 'Sudamérica', label: 'Venezuela (Caracas)' },
    { v: '37', g: 'Sudamérica', label: 'Ecuador (Quito)' },
    { v: '38', g: 'Sudamérica', label: 'Bolivia (La Paz)' },
    { v: '39', g: 'Sudamérica', label: 'Paraguay (Asunción, sin DST)' },
    { v: '40', g: 'Sudamérica', label: 'Chile (Santiago)' },
    { v: '41', g: 'Sudamérica', label: 'Argentina (Buenos Aires)' },
    { v: '42', g: 'Sudamérica', label: 'Uruguay (Montevideo)' },
    { v: '43', g: 'Sudamérica', label: 'Brasil Este (São Paulo, Río)' },
    { v: '44', g: 'Sudamérica', label: 'Brasil Oeste (Manaus)' },
    // África
    { v: '45', g: 'África', label: 'Marruecos (Casablanca, UTC+1)' },
    { v: '46', g: 'África', label: 'Argelia / Túnez' },
    { v: '47', g: 'África', label: 'Egipto (El Cairo)' },
    { v: '48', g: 'África', label: 'Sudáfrica (Johannesburgo)' },
    { v: '49', g: 'África', label: 'Nigeria (Lagos)' },
    { v: '50', g: 'África', label: 'Kenia (Nairobi)' },
    // Asia
    { v: '51', g: 'Asia', label: 'Israel (Jerusalén)' },
    { v: '52', g: 'Asia', label: 'Arabia Saudí (Riad)' },
    { v: '53', g: 'Asia', label: 'Emiratos Árabes (Dubái)' },
    { v: '54', g: 'Asia', label: 'Irán (Teherán)' },
    { v: '55', g: 'Asia', label: 'Afganistán (Kabul)' },
    { v: '56', g: 'Asia', label: 'Pakistán (Karachi)' },
    { v: '57', g: 'Asia', label: 'India (Nueva Delhi)' },
    { v: '58', g: 'Asia', label: 'Sri Lanka' },
    { v: '59', g: 'Asia', label: 'Nepal (Katmandú)' },
    { v: '60', g: 'Asia', label: 'Bangladés (Daca)' },
    { v: '61', g: 'Asia', label: 'Kazajistán (Almatý)' },
    { v: '62', g: 'Asia', label: 'Uzbekistán (Taskent)' },
    { v: '63', g: 'Asia', label: 'China (Pekín)' },
    { v: '64', g: 'Asia', label: 'Mongolia (Ulán Bator)' },
    { v: '65', g: 'Asia', label: 'Taiwán (Taipéi)' },
    { v: '66', g: 'Asia', label: 'Hong Kong' },
    { v: '67', g: 'Asia', label: 'Japón (Tokio)' },
    { v: '68', g: 'Asia', label: 'Corea (Seúl)' },
    { v: '69', g: 'Asia', label: 'Tailandia (Bangkok)' },
    { v: '70', g: 'Asia', label: 'Vietnam (Hanói)' },
    { v: '71', g: 'Asia', label: 'Indonesia (Yakarta)' },
    { v: '72', g: 'Asia', label: 'Indonesia (Bali)' },
    { v: '73', g: 'Asia', label: 'Malasia / Singapur' },
    { v: '74', g: 'Asia', label: 'Filipinas (Manila)' },
    { v: '75', g: 'Asia', label: 'Myanmar (Rangún)' },
    // Oceanía
    { v: '76', g: 'Oceanía', label: 'Australia Este (Sídney)' },
    { v: '77', g: 'Oceanía', label: 'Australia Central (Adelaida)' },
    { v: '78', g: 'Oceanía', label: 'Australia Oeste (Perth)' },
    { v: '79', g: 'Oceanía', label: 'Nueva Zelanda (Auckland)' },
    { v: '80', g: 'Oceanía', label: 'Papúa Nueva Guinea' },
    { v: '81', g: 'Oceanía', label: 'Fiyi' },
    // UTC fijos
    { v: '82',  g: 'UTC fijos', label: 'UTC+0:00' },
    { v: '83',  g: 'UTC fijos', label: 'UTC+1:00' },
    { v: '84',  g: 'UTC fijos', label: 'UTC+2:00' },
    { v: '85',  g: 'UTC fijos', label: 'UTC+3:00' },
    { v: '86',  g: 'UTC fijos', label: 'UTC+4:00' },
    { v: '87',  g: 'UTC fijos', label: 'UTC+5:00' },
    { v: '88',  g: 'UTC fijos', label: 'UTC+6:00' },
    { v: '89',  g: 'UTC fijos', label: 'UTC+7:00' },
    { v: '90',  g: 'UTC fijos', label: 'UTC+8:00' },
    { v: '91',  g: 'UTC fijos', label: 'UTC+9:00' },
    { v: '92',  g: 'UTC fijos', label: 'UTC+10:00' },
    { v: '93',  g: 'UTC fijos', label: 'UTC+11:00' },
    { v: '94',  g: 'UTC fijos', label: 'UTC+12:00' },
    { v: '95',  g: 'UTC fijos', label: 'UTC+13:00' },
    { v: '96',  g: 'UTC fijos', label: 'UTC+14:00' },
    { v: '97',  g: 'UTC fijos', label: 'UTC-1:00' },
    { v: '98',  g: 'UTC fijos', label: 'UTC-2:00' },
    { v: '99',  g: 'UTC fijos', label: 'UTC-3:00' },
    { v: '100', g: 'UTC fijos', label: 'UTC-4:00' },
    { v: '101', g: 'UTC fijos', label: 'UTC-5:00' },
    { v: '102', g: 'UTC fijos', label: 'UTC-6:00' },
    { v: '103', g: 'UTC fijos', label: 'UTC-7:00' },
    { v: '104', g: 'UTC fijos', label: 'UTC-8:00' },
    { v: '105', g: 'UTC fijos', label: 'UTC-9:00' },
    { v: '106', g: 'UTC fijos', label: 'UTC-10:00' },
    { v: '107', g: 'UTC fijos', label: 'UTC-11:00' },
    { v: '108', g: 'UTC fijos', label: 'UTC-12:00' }
];

function buildTzSelect(selected) {
    var s = "<select name='C_183' id='ntpTzPreset' class='ntp-tz-select'>";
    var currentGroup = '';
    for (var i = 0; i < NTP_TZ_PRESETS.length; i++) {
        var p = NTP_TZ_PRESETS[i];
        if (p.g !== currentGroup) {
            if (currentGroup !== '') s += "</optgroup>";
            currentGroup = p.g;
            s += "<optgroup label='" + p.g + "'>";
        }
        s += "<option value='" + p.v + "'" +
            (String(p.v) === String(selected) ? " selected" : "") + ">" +
            p.label + "</option>";
    }
    if (currentGroup !== '') s += "</optgroup>";
    s += "</select>";
    return s;
}

function safeCfgVal(value) {
    if (value === undefined || value === null) return '';
    return String(value);
}

