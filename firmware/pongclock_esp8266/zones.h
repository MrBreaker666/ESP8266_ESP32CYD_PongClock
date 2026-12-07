// Tijdzones voor de keuzelijst, in de volgorde en met de namen van Windows.
// std = zonder, dst = met automatische zomer-/wintertijd (leeg = daar bestaat geen zomertijd).
// De klok bewaart deze tekst: verander bestaande teksten niet, anders raakt de keuze kwijt.
// Regels uit tzdata 2026.6. De afkortingen (WAA enz.) dienen alleen om keuzes te onderscheiden.
#pragma once
#include <pgmspace.h>

struct TimeZoneChoice { char label[72]; char std[12]; char dst[44]; };
static const TimeZoneChoice TIME_ZONES[] PROGMEM = {
  { "(UTC-12:00) Internationale westelijke datumgrens", "WAA12", "" },  // Etc/GMT+12
  { "(UTC-11:00) Coordinated Universal Time-11", "WAB11", "" },  // Etc/GMT+11
  { "(UTC-10:00) Aleoeten", "WAC10", "WAC10YAC,M3.2.0,M11.1.0" },  // America/Adak
  { "(UTC-10:00) Hawaii", "HST10", "" },  // Pacific/Honolulu
  { "(UTC-09:30) Marquesaseilanden", "WAE9:30", "" },  // Pacific/Marquesas
  { "(UTC-09:00) Alaska", "AKST9", "AKST9AKDT,M3.2.0,M11.1.0" },  // America/Anchorage
  { "(UTC-09:00) Coordinated Universal Time-09", "WAG9", "" },  // Etc/GMT+9
  { "(UTC-07:00) Pacific Time (British Columbia)", "WAH7", "" },  // America/Vancouver
  { "(UTC-08:00) Baja California", "WAI8", "WAI8YAI,M3.2.0,M11.1.0" },  // America/Tijuana
  { "(UTC-08:00) Coordinated Universal Time-08", "WAJ8", "" },  // Etc/GMT+8
  { "(UTC-08:00) Pacific Time (V.S. en Canada)", "PST8", "PST8PDT,M3.2.0,M11.1.0" },  // America/Los_Angeles
  { "(UTC-06:00) Mountain Time (Alberta)", "WAL6", "" },  // America/Edmonton
  { "(UTC-07:00) Arizona", "WAM7", "" },  // America/Phoenix
  { "(UTC-07:00) La Paz, Mazatlan", "WAN7", "" },  // America/Mazatlan
  { "(UTC-07:00) Mountain Time (V.S. en Canada)", "MST7", "MST7MDT,M3.2.0,M11.1.0" },  // America/Denver
  { "(UTC-07:00) Yukon", "WAP7", "" },  // America/Whitehorse
  { "(UTC-05:00) Manitoba", "WAQ5", "" },  // America/Winnipeg
  { "(UTC-06:00) Centraal-Amerika", "WAR6", "" },  // America/Guatemala
  { "(UTC-06:00) Central Time (V.S. en Canada)", "CST6", "CST6CDT,M3.2.0,M11.1.0" },  // America/Chicago
  { "(UTC-06:00) Guadalajara, Mexico-stad, Monterrey", "WAT6", "" },  // America/Mexico_City
  { "(UTC-06:00) Paaseiland", "WAU6", "WAU6YAU,M9.1.6/22,M4.1.6/22" },  // Pacific/Easter
  { "(UTC-06:00) Saskatchewan", "WAV6", "" },  // America/Regina
  { "(UTC-05:00) Bogota, Lima, Quito, Rio Branco", "WAW5", "" },  // America/Bogota
  { "(UTC-05:00) Chetumal", "WAX5", "" },  // America/Cancun
  { "(UTC-05:00) Eastern Time (V.S. en Canada)", "EST5", "EST5EDT,M3.2.0,M11.1.0" },  // America/New_York
  { "(UTC-05:00) Haïti", "WAZ5", "WAZ5YAZ,M3.2.0,M11.1.0" },  // America/Port-au-Prince
  { "(UTC-05:00) Havana", "WBA5", "WBA5YBA,M3.2.0/0,M11.1.0/1" },  // America/Havana
  { "(UTC-05:00) Indiana (East)", "WBB5", "WBB5YBB,M3.2.0,M11.1.0" },  // America/Indiana/Indianapolis
  { "(UTC-05:00) Turks- en Caicoseilanden", "WBC5", "WBC5YBC,M3.2.0,M11.1.0" },  // America/Grand_Turk
  { "(UTC-04:00) Atlantic Time (Canada)", "WBD4", "WBD4YBD,M3.2.0,M11.1.0" },  // America/Halifax
  { "(UTC-04:00) Caracas", "WBE4", "" },  // America/Caracas
  { "(UTC-04:00) Cuiaba", "WBF4", "" },  // America/Cuiaba
  { "(UTC-04:00) Georgetown, La Paz, Manaus, San Juan", "AST4", "" },  // America/La_Paz
  { "(UTC-04:00) Santiago", "WBH4", "WBH4YBH,M9.1.6/24,M4.1.6/24" },  // America/Santiago
  { "(UTC-03:30) Newfoundland", "WBI3:30", "WBI3:30YBI,M3.2.0,M11.1.0" },  // America/St_Johns
  { "(UTC-03:00) Araguaina", "WBJ3", "" },  // America/Araguaina
  { "(UTC-03:00) Asuncion", "WBK3", "" },  // America/Asuncion
  { "(UTC-03:00) Brasilia", "WBL3", "" },  // America/Sao_Paulo
  { "(UTC-03:00) Buenos Aires", "WBM3", "" },  // America/Argentina/Buenos_Aires
  { "(UTC-03:00) Cayenne, Fortaleza", "SRT3", "" },  // America/Cayenne
  { "(UTC-03:00) Montevideo", "WBO3", "" },  // America/Montevideo
  { "(UTC-03:00) Punta Arenas", "WBP3", "" },  // America/Punta_Arenas
  { "(UTC-03:00) Saint-Pierre en Miquelon", "WBQ3", "WBQ3YBQ,M3.2.0,M11.1.0" },  // America/Miquelon
  { "(UTC-03:00) Salvador", "WBR3", "" },  // America/Bahia
  { "(UTC-02:00) Coordinated Universal Time-02", "WBS2", "" },  // Etc/GMT+2
  { "(UTC-02:00) Groenland", "WBT2", "WBT2YBT,M3.5.0/0,M10.5.0/0" },  // America/Nuuk
  { "(UTC-01:00) Azoren", "WBU1", "WBU1YBU,M3.5.0/0,M10.5.0/1" },  // Atlantic/Azores
  { "(UTC-01:00) Cabo Verde", "WBV1", "" },  // Atlantic/Cape_Verde
  { "(UTC) Coordinated Universal Time", "WBW0", "" },  // Etc/UTC
  { "(UTC+00:00) Casablanca", "WBX0", "" },  // Africa/Casablanca
  { "(UTC+00:00) Dublin, Edinburgh, Lissabon, Londen", "GMT0", "GMT0BST,M3.5.0/1,M10.5.0" },  // Europe/London
  { "(UTC+00:00) Monrovia, Reykjavik", "WBZ0", "" },  // Atlantic/Reykjavik
  { "(UTC+00:00) Sao Tome", "WCA0", "" },  // Africa/Sao_Tome
  { "(UTC+01:00) Amsterdam, Berlijn, Bern, Rome, Stockholm, Wenen", "CET-1", "CET-1CEST,M3.5.0,M10.5.0/3" },  // Europe/Amsterdam
  { "(UTC+01:00) Belgrado, Bratislava, Boedapest, Ljubljana, Praag", "WCC-1", "WCC-1YCC,M3.5.0,M10.5.0/3" },  // Europe/Budapest
  { "(UTC+01:00) Brussel, Kopenhagen, Madrid, Parijs", "WCD-1", "WCD-1YCD,M3.5.0,M10.5.0/3" },  // Europe/Paris
  { "(UTC+01:00) Sarajevo, Skopje, Warschau, Zagreb", "WCE-1", "WCE-1YCE,M3.5.0,M10.5.0/3" },  // Europe/Warsaw
  { "(UTC+01:00) West Central Africa", "WCF-1", "" },  // Africa/Lagos
  { "(UTC+02:00) Athene, Boekarest", "EET-2", "EET-2EEST,M3.5.0/3,M10.5.0/4" },  // Europe/Athens
  { "(UTC+02:00) Beiroet", "WCH-2", "WCH-2YCH,M3.5.0/0,M10.5.0/0" },  // Asia/Beirut
  { "(UTC+02:00) Caïro", "WCI-2", "WCI-2YCI,M4.5.5/0,M10.5.4/24" },  // Africa/Cairo
  { "(UTC+02:00) Chisinau", "WCJ-2", "WCJ-2YCJ,M3.5.0/3,M10.5.0/4" },  // Europe/Chisinau
  { "(UTC+02:00) Gaza, Hebron", "WCK-2", "WCK-2YCK,M3.4.4/50,M10.4.4/50" },  // Asia/Gaza
  { "(UTC+02:00) Harare, Pretoria", "WCL-2", "" },  // Africa/Johannesburg
  { "(UTC+02:00) Helsinki, Kiev, Riga, Sofia, Tallinn, Vilnius", "WCM-2", "WCM-2YCM,M3.5.0/3,M10.5.0/4" },  // Europe/Helsinki
  { "(UTC+02:00) Jeruzalem", "WCN-2", "WCN-2YCN,M3.4.4/26,M10.5.0" },  // Asia/Jerusalem
  { "(UTC+02:00) Juba", "WCO-2", "" },  // Africa/Juba
  { "(UTC+02:00) Kaliningrad", "WCP-2", "" },  // Europe/Kaliningrad
  { "(UTC+02:00) Khartoem", "WCQ-2", "" },  // Africa/Khartoum
  { "(UTC+02:00) Tripoli", "WCR-2", "" },  // Africa/Tripoli
  { "(UTC+02:00) Windhoek", "WCS-2", "" },  // Africa/Windhoek
  { "(UTC+03:00) Amman", "WCT-3", "" },  // Asia/Amman
  { "(UTC+03:00) Bagdad", "WCU-3", "" },  // Asia/Baghdad
  { "(UTC+03:00) Damascus", "WCV-3", "" },  // Asia/Damascus
  { "(UTC+03:00) Istanbul", "WCW-3", "" },  // Europe/Istanbul
  { "(UTC+03:00) Koeweit, Riyad", "WCX-3", "" },  // Asia/Riyadh
  { "(UTC+03:00) Minsk", "WCY-3", "" },  // Europe/Minsk
  { "(UTC+03:00) Moskou, Sint-Petersburg", "MSK-3", "" },  // Europe/Moscow
  { "(UTC+03:00) Nairobi", "WDA-3", "" },  // Africa/Nairobi
  { "(UTC+03:00) Wolgograd", "WDB-3", "" },  // Europe/Volgograd
  { "(UTC+03:30) Teheran", "WDC-3:30", "" },  // Asia/Tehran
  { "(UTC+04:00) Abu Dhabi, Muscat", "GST-4", "" },  // Asia/Dubai
  { "(UTC+04:00) Astrachan, Oeljanovsk", "WDE-4", "" },  // Europe/Astrakhan
  { "(UTC+04:00) Bakoe", "WDF-4", "" },  // Asia/Baku
  { "(UTC+04:00) Erevan", "WDG-4", "" },  // Asia/Yerevan
  { "(UTC+04:00) Izhevsk, Samara", "WDH-4", "" },  // Europe/Samara
  { "(UTC+04:00) Port Louis", "WDI-4", "" },  // Indian/Mauritius
  { "(UTC+04:00) Saratov", "WDJ-4", "" },  // Europe/Saratov
  { "(UTC+04:00) Tbilisi", "WDK-4", "" },  // Asia/Tbilisi
  { "(UTC+04:30) Kaboel", "WDL-4:30", "" },  // Asia/Kabul
  { "(UTC+05:00) Asjchabad, Tasjkent", "WDM-5", "" },  // Asia/Tashkent
  { "(UTC+05:00) Astana", "WDN-5", "" },  // Asia/Almaty
  { "(UTC+05:00) Ekaterinburg", "WDO-5", "" },  // Asia/Yekaterinburg
  { "(UTC+05:00) Islamabad, Karachi", "WDP-5", "" },  // Asia/Karachi
  { "(UTC+05:30) Chennai, Kolkata, Mumbai, New Delhi", "IST-5:30", "" },  // Asia/Kolkata
  { "(UTC+05:30) Sri Jayawardenepura", "WDR-5:30", "" },  // Asia/Colombo
  { "(UTC+05:45) Kathmandu", "WDS-5:45", "" },  // Asia/Kathmandu
  { "(UTC+06:00) Bishkek", "WDT-6", "" },  // Asia/Bishkek
  { "(UTC+06:00) Dhaka", "WDU-6", "" },  // Asia/Dhaka
  { "(UTC+06:00) Omsk", "WDV-6", "" },  // Asia/Omsk
  { "(UTC+06:30) Yangon (Rangoon)", "WDW-6:30", "" },  // Asia/Yangon
  { "(UTC+07:00) Bangkok, Hanoi, Jakarta", "ICT-7", "" },  // Asia/Bangkok
  { "(UTC+07:00) Barnaul, Gorno-Altajsk", "WDY-7", "" },  // Asia/Barnaul
  { "(UTC+07:00) Hovd", "WDZ-7", "" },  // Asia/Hovd
  { "(UTC+07:00) Krasnoyarsk", "WEA-7", "" },  // Asia/Krasnoyarsk
  { "(UTC+07:00) Novosibirsk", "WEB-7", "" },  // Asia/Novosibirsk
  { "(UTC+07:00) Tomsk", "WEC-7", "" },  // Asia/Tomsk
  { "(UTC+08:00) Beijing (Peking), Chongqing, Hongkong SAR, Urumqi", "CST-8", "" },  // Asia/Shanghai
  { "(UTC+08:00) Irkoetsk", "WEE-8", "" },  // Asia/Irkutsk
  { "(UTC+08:00) Kuala Lumpur, Singapore", "WEF-8", "" },  // Asia/Singapore
  { "(UTC+08:00) Perth", "WEG-8", "" },  // Australia/Perth
  { "(UTC+08:00) Taipei", "WEH-8", "" },  // Asia/Taipei
  { "(UTC+08:00) Ulaanbaatar", "WEI-8", "" },  // Asia/Ulaanbaatar
  { "(UTC+08:45) Eucla", "WEJ-8:45", "" },  // Australia/Eucla
  { "(UTC+09:00) Jakoetsk", "WEK-9", "" },  // Asia/Yakutsk
  { "(UTC+09:00) Osaka, Sapporo, Tokio", "JST-9", "" },  // Asia/Tokyo
  { "(UTC+09:00) Pyongyang", "WEM-9", "" },  // Asia/Pyongyang
  { "(UTC+09:00) Seoul", "WEN-9", "" },  // Asia/Seoul
  { "(UTC+09:00) Tsjita", "WEO-9", "" },  // Asia/Chita
  { "(UTC+09:30) Adelaide", "WEP-9:30", "WEP-9:30YEP,M10.1.0,M4.1.0/3" },  // Australia/Adelaide
  { "(UTC+09:30) Darwin", "WEQ-9:30", "" },  // Australia/Darwin
  { "(UTC+10:00) Brisbane", "WER-10", "" },  // Australia/Brisbane
  { "(UTC+10:00) Canberra, Melbourne, Sydney", "AEST-10", "AEST-10AEDT,M10.1.0,M4.1.0/3" },  // Australia/Sydney
  { "(UTC+10:00) Guam, Port Moresby", "WET-10", "" },  // Pacific/Port_Moresby
  { "(UTC+10:00) Hobart", "WEU-10", "WEU-10YEU,M10.1.0,M4.1.0/3" },  // Australia/Hobart
  { "(UTC+10:00) Vladivostok", "WEV-10", "" },  // Asia/Vladivostok
  { "(UTC+10:30) Lord Howe Island", "WEW-10:30", "WEW-10:30YEW-11,M10.1.0,M4.1.0" },  // Australia/Lord_Howe
  { "(UTC+11:00) Bougainville", "WEX-11", "" },  // Pacific/Bougainville
  { "(UTC+11:00) Chokurdakh", "WEY-11", "" },  // Asia/Srednekolymsk
  { "(UTC+11:00) Magadan", "WEZ-11", "" },  // Asia/Magadan
  { "(UTC+11:00) Norfolkeiland", "WFA-11", "WFA-11YFA,M10.1.0,M4.1.0/3" },  // Pacific/Norfolk
  { "(UTC+11:00) Sachalin", "WFB-11", "" },  // Asia/Sakhalin
  { "(UTC+11:00) Salomonseilanden, Nieuw-Caledonië", "WFC-11", "" },  // Pacific/Guadalcanal
  { "(UTC+12:00) Anadyr, Petropavlovsk-Kamtsjatski", "WFD-12", "" },  // Asia/Kamchatka
  { "(UTC+12:00) Auckland, Wellington", "NZST-12", "NZST-12NZDT,M9.5.0,M4.1.0/3" },  // Pacific/Auckland
  { "(UTC+12:00) Coordinated Universal Time+12", "WFF-12", "" },  // Etc/GMT-12
  { "(UTC+12:00) Fiji", "WFG-12", "" },  // Pacific/Fiji
  { "(UTC+12:45) Chatham Islands", "WFH-12:45", "WFH-12:45YFH,M9.5.0/2:45,M4.1.0/3:45" },  // Pacific/Chatham
  { "(UTC+13:00) Coordinated Universal Time+13", "WFI-13", "" },  // Etc/GMT-13
  { "(UTC+13:00) Nuku'alofa", "WFJ-13", "" },  // Pacific/Tongatapu
  { "(UTC+13:00) Samoa", "WFK-13", "" },  // Pacific/Apia
  { "(UTC+14:00) Kiritimati-eiland", "WFL-14", "" },  // Pacific/Kiritimati
};
#define TIME_ZONE_COUNT ((int)(sizeof(TIME_ZONES) / sizeof(TIME_ZONES[0])))
