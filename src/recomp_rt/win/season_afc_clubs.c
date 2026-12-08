/* The clubs of the AFC Champions League (A) and of ACL Two (B) by nation, and their names in the databases (0.7.4
 * slice i1, items C24 and C25; season_afc_clubs.h). Pure: no game memory. Sources: the section on the teams of each
 * edition's page on en.wikipedia.org, read on 2 December 2026 (docs/research/2026-12-02-afc-conmebol-cups.md, section 3;
 * 2002-03, 2009 to 2012, 2021 and 2022 with the qualifying pages). The year of a row is the object's (the start year of
 * the season). The clubs of a nation are in the order of their places: the group or league stage first, then the later
 * round of the qualifying before the earlier one, in the order of the page. A disqualified club of 2006 and 2007 has no
 * place (the page's form). 2021 and 2022: the entrants before the withdrawals (the form of the row). 0.8.3 (F420): the two
 * play-off clubs of Thailand of 2021, 2022 and 2023-24 in the order of the real ties (season_club_chain_rows.c pairs them
 * in the order of the places); Japan 2026-27: the first three of J1 2025, the special season's champion, then the ACL Two
 * holder (r7-afc.md item 8). */
#include "season_afc_clubs.h"

#include <string.h>

static const struct { char cup; int year; const char *clubs; } rows[] = {
    {'A', 2002, "IRN Persepolis;Esteghlal|IRQ Al-Talaba;Al-Zawraa|KSA Al-Hilal;Al-Ahli Jeddah|"
               "UAE Al-Ain;Al-Ahli Dubai|KUW Al-Arabi;Kuwait SC|QAT Gharafa;Al-Sadd|TJK Regar;Khujand|"
               "TKM Nisa;Kopetdag|UZB Neftchi;Pakhtakor|YEM Al-Ahli|JOR Al-Faisaly;Al-Wehdat|PLE Al-Quds;Al-Aqsa|"
               "SYR Al-Jaish;Al-Ittihad|BHR Busaiteen;Riffa|KGZ Zhashtyk|LIB Nejmeh;Ansar|OMA Al-Nasr|"
               "CHN Dalian;Shanghai Shenhua|JPN Kashima;Shimizu|KOR Seongnam;Daejeon|THA BEC Tero;Osotsapa|"
               "VIE Saigon Port|HKG South China|MDV Club Valencia;New Radiant|SIN Geylang;Home United|"
               "MAC Monte Carlo|BRU DPMM|IDN Persita;Petrokimia|IND Churchill;Mohun Bagan|SRI Saunders;Air Force"},
    {'A', 2003, "BHR Riffa;Al-Ahli|IRN Sepahan;Zob Ahan|IRQ Al-Shorta;Al-Quwa|KUW Al-Qadisiya;Al-Arabi|"
               "QAT Qatar SC;Al-Sadd|KSA Al-Ittihad;Al-Hilal|UAE Al-Wahda;Sharjah|UZB Pakhtakor;Neftchi|"
               "CHN Shanghai Shenhua;Dalian|IDN Persik;PSM|JPN Yokohama Marinos;Jubilo|KOR Seongnam;Jeonbuk|"
               "THA Krung Thai;BEC Tero|VIE Hoang Anh;Binh Dinh"},
    {'A', 2004, "IRN PAS;Sepahan|IRQ Al-Zawraa;Al-Shorta|KUW Al-Salmiya;Kuwait SC|QAT Al-Sadd;Al-Rayyan|"
               "KSA Al-Shabab;Al-Ahli Jeddah|SYR Al-Wahda;Al-Jaish|UAE Al-Ain;Al-Ahli Dubai|UZB Pakhtakor;Neftchi|"
               "CHN Shenzhen;Shandong|IDN Persebaya;PSM|JPN Yokohama Marinos;Jubilo|KOR Suwon Bluewings;Busan|"
               "THA Krung Thai;BEC Tero|VIE Hoang Anh;Binh Dinh"},
    {'A', 2005, "IRN Foolad;Saba|IRQ Al-Quwa;Al-Minaa|KUW Al-Qadisiya;Al-Arabi|QAT Gharafa;Al-Sadd|"
               "KSA Al-Hilal;Al-Shabab|SYR Al-Ittihad;Al-Karamah|UAE Al-Wahda;Al-Ain|UZB Pakhtakor;Mashal|"
               "CHN Dalian;Shanghai Shenhua|JPN Gamba;Tokyo Verdy|KOR Ulsan;Jeonbuk|VIE Long An;Da Nang"},
    {'A', 2006, "IRN Sepahan|IRQ Al-Zawraa;Al-Najaf|KUW Kuwait SC;Al-Arabi|QAT Al-Sadd;Al-Rayyan|"
               "KSA Al-Shabab;Al-Hilal|SYR Al-Karamah;Al-Ittihad|UAE Al-Wahda;Al-Ain|UZB Pakhtakor;Neftchi|"
               "AUS Adelaide United;Sydney FC|CHN Shandong;Shanghai Shenhua|IDN Persik;Arema|JPN Urawa;Kawasaki|"
               "KOR Seongnam;Jeonnam|THA Bangkok University|VIE Long An"},
    {'A', 2007, "IRN Saipa;Sepahan|IRQ Erbil;Al-Quwa|KUW Kuwait SC;Al-Qadisiya|QAT Al-Sadd;Gharafa|"
               "KSA Al-Ittihad;Al-Ahli Jeddah|SYR Al-Karamah;Al-Ittihad|UAE Al-Wasl;Al-Wahda|"
               "UZB Pakhtakor;Bunyodkor|AUS Melbourne Victory;Adelaide United|CHN Changchun;Beijing Guoan|"
               "JPN Kashima;Gamba|KOR Pohang;Jeonnam|THA Chonburi;Krung Thai|VIE Binh Duong;Nam Dinh"},
    {'A', 2008, "KSA Al-Hilal;Al-Shabab;Al-Ittihad;Al-Ettifaq|UAE Al-Shabab;Al-Ahli Dubai;Al-Jazira;Sharjah|"
               "IRN Persepolis;Esteghlal;Sepahan;Saba|UZB Bunyodkor;Pakhtakor|QAT Gharafa;Umm Salal|IND Dempo|"
               "JPN Gamba;Kashima;Kawasaki;Nagoya|KOR Suwon Bluewings;Pohang;FC Seoul;Ulsan|"
               "CHN Shandong;Shanghai Shenhua;Beijing Guoan;Tianjin Teda|AUS Central Coast;Newcastle|"
               "IDN Sriwijaya;PSMS|SIN Singapore Armed Forces|THA PEA"},
    {'A', 2009, "IRN Esteghlal;Zob Ahan;Mes Kerman;Sepahan|KSA Al-Ittihad;Al-Shabab;Al-Hilal;Al-Ahli Jeddah|"
               "UAE Al-Ahli Dubai;Al-Ain;Al-Jazira;Al-Wahda|QAT Gharafa;Al-Sadd|UZB Bunyodkor;Pakhtakor|"
               "IND Churchill|SYR Al-Karamah|CHN Beijing Guoan;Changchun;Henan;Shandong|"
               "JPN Kashima;Kawasaki;Gamba;Hiroshima|KOR Pohang;Jeonbuk;Suwon Bluewings;Seongnam|"
               "AUS Melbourne Victory;Adelaide United|IDN Persipura;Sriwijaya|SIN Singapore Armed Forces|"
               "THA Muangthong|VIE Da Nang"},
    {'A', 2010, "IRN Sepahan;Persepolis;Zob Ahan;Esteghlal|KSA Al-Hilal;Al-Ittihad;Al-Nassr;Al-Shabab|"
               "UAE Al-Wahda;Emirates;Al-Jazira;Al-Ain|QAT Gharafa;Al-Rayyan;Al-Sadd|UZB Bunyodkor;Pakhtakor|"
               "IND Dempo|SYR Al-Ittihad|JPN Nagoya;Kashima;Gamba;Cerezo|"
               "CHN Shandong;Tianjin Teda;Shanghai Shenhua;Hangzhou|KOR FC Seoul;Suwon Bluewings;Jeju;Jeonbuk|"
               "AUS Sydney FC;Melbourne Victory|IDN Arema;Sriwijaya|THA Muangthong"},
    {'A', 2011, "QAT Lekhwiya;Al-Rayyan;Gharafa;Al-Arabi|KSA Al-Hilal;Al-Ahli Jeddah;Al-Ittihad;Al-Ettifaq|"
               "UAE Al-Jazira;Baniyas;Al-Nasr;Al-Shabab|UZB Pakhtakor;Nasaf;Bunyodkor;Neftchi|"
               "IRN Sepahan;Persepolis;Esteghlal;Zob Ahan|JPN Kashiwa;FC Tokyo;Nagoya;Gamba|"
               "KOR Jeonbuk;Seongnam;Ulsan;Pohang|CHN Guangzhou;Tianjin Teda;Beijing Guoan|"
               "AUS Brisbane Roar;Central Coast;Adelaide United|THA Buriram;Chonburi|IDN Persipura"},
    {'A', 2012, "KSA Al-Shabab;Al-Ahli Jeddah;Al-Hilal;Al-Ettifaq|QAT Lekhwiya;Gharafa;El Jaish;Al-Rayyan|"
               "IRN Sepahan;Esteghlal;Tractor;Saba|UAE Al-Ain;Al-Jazira;Al-Nasr;Al-Shabab|"
               "UZB Pakhtakor;Bunyodkor;Lokomotiv|JPN Hiroshima;Kashiwa;Sendai;Urawa|"
               "KOR FC Seoul;Pohang;Jeonbuk;Suwon Bluewings|CHN Guangzhou;Jiangsu;Beijing Guoan;Guizhou|"
               "AUS Central Coast;Brisbane Roar|THA Muangthong;Buriram"},
    {'A', 2013, "IRN Esteghlal;Sepahan;Tractor;Foolad|KSA Al-Fateh;Al-Ittihad;Al-Hilal;Al-Shabab|"
               "UAE Al-Ain;Al-Ahli Dubai;Al-Jazira;Baniyas|QAT Al-Sadd;Al-Rayyan;Lekhwiya;El Jaish|"
               "UZB Bunyodkor;Lokomotiv;Nasaf|JOR Shabab Al-Ordon|OMA Al-Suwaiq|BHR Al-Hidd|IRQ Al-Shorta|"
               "KUW Kuwait SC;Al-Qadisiya|JPN Hiroshima;Yokohama Marinos;Kawasaki;Cerezo|"
               "KOR Pohang;Ulsan;Jeonbuk;FC Seoul|CHN Guangzhou;Guizhou;Shandong;Beijing Guoan|"
               "AUS Western Sydney;Central Coast;Melbourne Victory|THA Buriram;Muangthong;Chonburi|IND Pune|"
               "SIN Tampines|HKG South China|VIE Hanoi T&T"},
    {'A', 2014, "KSA Al-Nassr;Al-Shabab;Al-Hilal;Al-Ahli Jeddah|IRN Foolad;Tractor;Persepolis;Naft Tehran|"
               "UZB Pakhtakor;Lokomotiv;Nasaf;Bunyodkor|UAE Al-Ahli Dubai;Al-Ain;Al-Wahda;Al-Jazira|"
               "QAT Lekhwiya;Al-Sadd;El Jaish|KUW Al-Qadisiya|JOR Al-Wehdat|OMA Al-Nahda|BHR Riffa|"
               "KOR Jeonbuk;Seongnam;Suwon Bluewings;FC Seoul|JPN Gamba;Urawa;Kashima;Kashiwa|"
               "AUS Brisbane Roar;Western Sydney;Central Coast|CHN Guangzhou;Shandong;Beijing Guoan;Guangzhou R&F|"
               "THA Buriram;Bangkok Glass;Chonburi|VIE Binh Duong;Hanoi T&T|IDN Persib|HKG Kitchee|MYA Yadanarbon|"
               "MAS Johor|IND Bengaluru|SIN Warriors"},
    {'A', 2015, "KSA Al-Nassr;Al-Hilal;Al-Ahli Jeddah;Al-Ittihad|IRN Sepahan;Zob Ahan;Tractor;Naft Tehran|"
               "UZB Pakhtakor;Nasaf;Lokomotiv;Bunyodkor|UAE Al-Ain;Al-Nasr;Al-Jazira;Al-Shabab|"
               "QAT Lekhwiya;Al-Sadd;El Jaish|JOR Al-Wehdat|KOR Jeonbuk;FC Seoul;Suwon Bluewings;Pohang|"
               "JPN Hiroshima;Gamba;Urawa;FC Tokyo|AUS Melbourne Victory;Sydney FC;Adelaide United|"
               "CHN Guangzhou;Jiangsu;Shanghai Port;Shandong|THA Buriram;Muangthong;Chonburi|"
               "VIE Binh Duong;Hanoi T&T|HKG Kitchee|MYA Yangon United|MAS Johor|IND Mohun Bagan|SIN Tampines"},
    {'A', 2016, "UAE Al-Ahli Dubai;Al-Jazira;Al-Ain;Al-Wahda|KSA Al-Ahli Jeddah;Al-Hilal;Al-Taawoun;Al-Fateh|"
               "IRN Esteghlal Khuzestan;Zob Ahan;Persepolis;Esteghlal|QAT Al-Rayyan;Lekhwiya;El Jaish;Al-Sadd|"
               "UZB Lokomotiv;Bunyodkor;Nasaf|JOR Al-Wehdat|IND Bengaluru|BHR Al-Hidd|"
               "KOR FC Seoul;Suwon Bluewings;Jeju;Ulsan|JPN Kashima;Urawa;Kawasaki;Gamba|"
               "CHN Guangzhou;Jiangsu;Shanghai Port;Shanghai Shenhua|"
               "AUS Adelaide United;Western Sydney;Brisbane Roar|THA Muangthong;Sukhothai;Bangkok University|"
               "HKG Eastern;Kitchee|VIE Hanoi T&T|MAS Johor|MYA Yadanarbon|PHI Global|SIN Tampines"},
    {'A', 2017, "UAE Al-Jazira;Al-Wahda;Al-Wasl;Al-Ain|KSA Al-Hilal;Al-Ahli Jeddah|"
               "IRN Persepolis;Esteghlal;Tractor;Zob Ahan|QAT Lekhwiya;Al-Sadd;Al-Rayyan;Gharafa|"
               "UZB Lokomotiv;Nasaf;Pakhtakor|JOR Al-Faisaly|IND Aizawl|BHR Malkiya|"
               "KOR Jeonbuk;Ulsan;Jeju;Suwon Bluewings|JPN Kawasaki;Cerezo;Kashima;Kashiwa|"
               "CHN Guangzhou;Shanghai Shenhua;Shanghai Port;Tianjin Quanjian|"
               "AUS Sydney FC;Melbourne Victory;Brisbane Roar|THA Buriram;Chiangrai;Muangthong|HKG Kitchee;Eastern|"
               "VIE Thanh Hoa|MAS Johor|IDN Bali United|MYA Shan United|PHI Ceres|SIN Tampines"},
    {'A', 2018, "UAE Al-Ain;Al-Wahda;Al-Wasl;Al-Nasr|KSA Al-Hilal;Al-Ittihad;Al-Ahli Jeddah;Al-Nassr|"
               "QAT Lekhwiya;Al-Sadd;Al-Rayyan;Gharafa|IRN Persepolis;Esteghlal;Zob Ahan;Saipa|"
               "UZB Lokomotiv;AGMK;Pakhtakor|IRQ Al-Zawraa;Al-Quwa|TJK Istiklol|IND Minerva|JOR Al-Wehdat|"
               "KUW Kuwait SC|KOR Jeonbuk;Daegu;Gyeongnam;Ulsan|CHN Shanghai Port;Beijing Guoan;Guangzhou;Shandong|"
               "JPN Kawasaki;Urawa;Hiroshima;Kashima|AUS Sydney FC;Melbourne Victory;Newcastle|"
               "THA Buriram;Chiangrai;Bangkok University|MAS Johor;Perak|HKG Kitchee|VIE Hanoi T&T|PHI Ceres|"
               "SIN Home United|IDN Persija|MYA Yangon United"},
    {'A', 2019, "UAE Sharjah;Al-Ahli Dubai;Al-Wahda;Al-Ain|KSA Al-Nassr;Al-Taawoun;Al-Hilal;Al-Ahli Jeddah|"
               "QAT Al-Sadd;Lekhwiya;Al-Sailiya;Al-Rayyan|IRN Persepolis;Sepahan;Esteghlal;Shahr Khodro|"
               "UZB Pakhtakor;Lokomotiv;Bunyodkor|IRQ Al-Shorta;Al-Zawraa|TJK Istiklol|IND Chennai City|"
               "JOR Al-Faisaly|KUW Kuwait SC|BHR Riffa|KOR Jeonbuk;Suwon Bluewings;Ulsan;FC Seoul|"
               "CHN Guangzhou;Shanghai Shenhua;Beijing Guoan;Shanghai Port|"
               "JPN Yokohama Marinos;Kobe;FC Tokyo;Kashima|AUS Perth Glory;Sydney FC;Melbourne Victory|"
               "THA Chiangrai;Port FC;Buriram|MAS Johor;Kedah|HKG Tai Po|VIE Ho Chi Minh City|PHI Ceres|"
               "SIN Tampines|IDN Bali United|MYA Shan United"},
    {'A', 2020, "QAT Lekhwiya;Al-Sadd;Al-Rayyan;Gharafa|KSA Al-Hilal;Al-Nassr;Al-Ahli Jeddah;Al-Wehda|"
               "IRN Persepolis;Tractor;Esteghlal;Foolad|UAE Sharjah;Al-Ahli Dubai;Al-Wahda;Al-Ain|"
               "IRQ Al-Shorta;Al-Zawraa;Al-Quwa|UZB Pakhtakor;AGMK|JOR Al-Wehdat|IND FC Goa|TJK Istiklol|"
               "CHN Jiangsu;Guangzhou;Beijing Guoan;Shanghai Port|JPN Kawasaki;Gamba;Nagoya;Cerezo|"
               "KOR Jeonbuk;Ulsan;Pohang;Daegu|THA BG Pathum;Port FC;Ratchaburi;Chiangrai|"
               "AUS Sydney FC;Melbourne City;Brisbane Roar|PHI Ceres;Kaya|VIE Viettel|MAS Johor|SIN Tampines|"
               "HKG Kitchee|MYA Shan United"},
    {'A', 2021, "QAT Al-Sadd;Lekhwiya;Al-Rayyan;Gharafa|KSA Al-Hilal;Al-Faisaly;Al-Shabab;Al-Taawoun|"
               "IRN Foolad;Sepahan|UAE Al-Jazira;Al-Ahli Dubai;Baniyas;Sharjah|IRQ Al-Quwa;Al-Zawraa|"
               "UZB Pakhtakor;Nasaf|JOR Al-Wehdat|IND Mumbai City|TJK Istiklol|TKM Ahal|SYR Al-Jaish|"
               "CHN Shandong;Shanghai Port;Guangzhou;Changchun|JPN Kawasaki;Urawa;Yokohama Marinos;Kobe|"
               "KOR Jeonbuk;Jeonnam;Ulsan;Daegu|THA BG Pathum;Chiangrai;Port FC;Buriram|"
               "AUS Melbourne City;Sydney FC;Melbourne Victory|PHI Ceres;Kaya|VIE Hoang Anh|MAS Johor|SIN Lion City|"
               "HKG Kitchee|MYA Shan United"},
    {'A', 2023, "KSA Al-Hilal;Al-Ittihad;Al-Fayha;Al-Nassr|IRN Persepolis;Nassaji;Sepahan;Tractor|"
               "QAT Al-Sadd;Lekhwiya;Al-Arabi;Al-Wakrah|UZB Pakhtakor;Nasaf;Navbahor;AGMK|"
               "UAE Al-Ain;Sharjah;Al-Ahli Dubai|JOR Al-Faisaly;Al-Wehdat|TJK Istiklol|IRQ Al-Quwa|TKM Ahal|"
               "IND Mumbai City|BAN Bashundhara|OMA Al-Seeb|KOR Ulsan;Jeonbuk;Pohang;Incheon|"
               "JPN Yokohama Marinos;Kofu;Kawasaki;Urawa|CHN Wuhan Three;Shandong;Zhejiang;Shanghai Port|"
               "THA Buriram;Bangkok University;Port FC;BG Pathum|HKG Kitchee;Lee Man;Rangers|VIE Hanoi T&T;Haiphong|"
               "PHI Kaya|MAS Johor|AUS Melbourne City|SIN Lion City|IDN Bali United"},
    {'A', 2024, "UAE Al-Ain;Al-Wasl;Al-Ahli Dubai|KSA Al-Hilal;Al-Nassr;Al-Ahli Jeddah|QAT Al-Sadd;Al-Rayyan;Gharafa|"
               "IRN Persepolis;Esteghlal;Sepahan|UZB Pakhtakor|IRQ Al-Shorta|JPN Kobe;Kawasaki;Yokohama Marinos|"
               "KOR Ulsan;Pohang;Gwangju|CHN Shanghai Port;Shanghai Shenhua;Shandong|THA Buriram;Bangkok University|"
               "AUS Central Coast|MAS Johor"},
    {'A', 2025, "KSA Al-Ahli Jeddah;Al-Ittihad;Al-Hilal|UAE Al-Ahli Dubai;Sharjah;Al-Wahda|"
               "QAT Al-Sadd;Gharafa;Lekhwiya|IRN Tractor;Sepahan|UZB Nasaf|IRQ Al-Shorta|JPN Kobe;Hiroshima;Machida|"
               "KOR Ulsan;Gangwon;FC Seoul|CHN Shanghai Port;Shanghai Shenhua;Chengdu|"
               "THA Buriram;Bangkok University|AUS Melbourne City|MAS Johor"},
    {'A', 2026, "KSA Al-Ahli Jeddah;Al-Nassr;Al-Hilal;Al-Qadsiah;Al-Ittihad|"
               "UAE Al-Ain;Al-Ahli Dubai;Al-Wasl;Al-Jazira|QAT Al-Sadd;Gharafa;Al-Shamal|IRN Esteghlal;Tractor|"
               "UZB Neftchi;Pakhtakor|IRQ Al-Quwa|JOR Al-Hussein|JPN Kashima;Kashiwa;Kyoto;Kobe;Gamba|"
               "KOR Jeonbuk;Daejeon;Pohang;Gangwon|THA Buriram;Port FC;Ratchaburi|CHN Shanghai Port;Beijing Guoan|"
               "AUS Newcastle;Adelaide United|MAS Johor|VIE Cong An"},
    {'B', 2024, "KSA Al-Taawoun|QAT Al-Wakrah|IRN Tractor|UAE Sharjah|UZB Nasaf|IRQ Al-Quwa|JOR Al-Hussein;Al-Wehdat|"
               "TJK Istiklol;Ravshan|IND Mohun Bagan;East Bengal|BHR Al-Khaldiya;Al-Ahli|KUW Kuwait SC|"
               "TKM Altyn Asyr|JPN Hiroshima|KOR Jeonbuk|CHN Zhejiang|THA Port FC;Muangthong|AUS Sydney FC|"
               "MAS Selangor|VIE Nam Dinh|HKG Lee Man;Eastern|PHI Kaya;Cebu|SIN Lion City;Tampines|IDN Persib"},
    {'B', 2025, "KSA Al-Nassr|UAE Al-Wasl|QAT Al-Ahli|IRN Esteghlal|UZB Andijon|IRQ Al-Zawraa|"
               "JOR Al-Hussein;Al-Wehdat|BHR Al-Muharraq;Al-Khaldiya|IND Mohun Bagan;FC Goa|TJK Istiklol;Regar|"
               "TKM Arkadag;Ahal|OMA Al-Seeb|JPN Gamba|KOR Pohang|CHN Beijing Guoan|THA BG Pathum;Ratchaburi|"
               "AUS Macarthur|MAS Selangor|VIE Nam Dinh;Cong An|HKG Tai Po;Eastern|SIN Lion City;Tampines|"
               "PHI Kaya;Manila Digger|IDN Persib"},
    {'B', 2026, "KSA Al-Taawoun|UAE Al-Wahda|QAT Al-Rayyan|IRN Gol Gohar|UZB Nasaf|IRQ Al-Shorta|JOR Al-Faisaly|"
               "BHR Al-Muharraq;Al-Khaldiya|OMA Al-Seeb;Al-Nahda|KUW Kuwait SC;Al-Arabi|IND East Bengal;FC Goa|"
               "TKM Arkadag|JPN Machida|KOR FC Seoul|THA BG Pathum|CHN Shanghai Shenhua|AUS Melbourne Victory|"
               "MAS Kuching|VIE Viettel|SIN Lion City;Tampines|HKG Kitchee;Tai Po|CAM Svay Rieng;Phnom Penh Crown|"
               "IDN Persib|PHI Manila Digger"},
};

/* A club whose names in the databases are not its name above without the article: texts of the long or the short name
 * in letters and digits only ("=" the whole name). Renamed clubs keep their record, so the texts hold their old and new
 * names (read in the club.dat of the databases of the starts). */
static const struct { const char *code, *club, *texts; } names[] = {
    {"AUS", "Brisbane Roar", "brisbaneroar/queenslandroar"},
    {"AUS", "Melbourne City", "=melbournecity/=melbournecityfc/melbourneheart"},
    {"IDN", "Persita", "=persita/persitatangerang"},
    {"AUS", "Central Coast", "centralcoastmariners"},
    {"AUS", "Macarthur", "=macarthurfc"},
    {"AUS", "Newcastle", "newcastleunitedjets/newcastlejets/newcastlebreakers"},
    {"AUS", "Sydney FC", "=sydneyfc/sydneyfootballclub"},
    {"AUS", "Western Sydney", "westernsydneywanderers"},
    {"BAN", "Bashundhara", "bashundhara"},
    {"BHR", "Al-Ahli", "=alahlibhr"},
    {"BHR", "Al-Hidd", "hidd"},
    {"BHR", "Al-Khaldiya", "khaldiya/khalidiya"},
    {"BHR", "Al-Muharraq", "=muharraq/=almuharraq/muharraqclub"},
    {"BHR", "Busaiteen", "busaiteen/besaiteen"},
    {"BHR", "Malkiya", "malkiya/malikiya"},
    {"BHR", "Riffa", "=riffa/=alriffa/=westriffa"},
    {"CHN", "Changchun", "changchunyatai"},
    {"CHN", "Chengdu", "chengdurongcheng/chengdubettercity"},
    {"CHN", "Dalian", "dalianshide/daliansande/dalianwanda"},
    {"CHN", "Guangzhou", "guangzhouevergrande/guangzhoupharmaceutical/=guangzhoufc/guangzhoujili"},
    {"CHN", "Guangzhou R&F", "guangzhourf/guangzhoucity/changshaginde/shenyangginde/shenyangjinde/shenzhenphoenix"},
    {"CHN", "Guizhou", "guizhourenhe/beijingrenhe/shaanxibaorong/shaanxizhongjian/shaanxichanba/shaanxirenhe"},
    {"CHN", "Hangzhou", "greentown/zhejianglucheng/=zhejiangfc/zhejiangpro"},
    {"CHN", "Henan", "henanjianye/=henanfc/henansongshan/henanconstruction"},
    {"CHN", "Jiangsu", "jiangsushuntian/jiangsusuning/jiangsusainty/=jiangsufc"},
    {"CHN", "Shandong", "shandongluneng/shandongtaishan"},
    {"CHN", "Shanghai Port", "shanghaiport/shanghaisipg/shanghaieastasia/shanghaidongya"},
    {"CHN", "Shenzhen", "shenzhenjianlibao/shenzhenpingan/=shenzhenfc/shenzhenshangqingyin/=shenzhen"},
    {"CHN", "Tianjin Quanjian", "tianjinquanjian/tianjintianhai/tianjinsongjiang"},
    {"CHN", "Tianjin Teda", "tianjinteda/tianjinjinmen"},
    {"CHN", "Wuhan Three", "wuhanthreetowns"},
    {"CHN", "Zhejiang", "greentown/zhejianglucheng/=zhejiangfc/zhejiangpro"},
    {"HKG", "Eastern", "=eastern/=easternsc/=easternathleticassociation/=easternaa"},
    {"HKG", "Rangers", "hongkongrangers/biuchunrangers"},
    {"IDN", "Arema", "=arema/aremamalang/=aremafc"},
    {"IDN", "PSM", "=psm/psmmakassar"},
    {"IDN", "Persib", "=persib/persibbandung"},
    {"IDN", "Persija", "=persija/persijajakarta"},
    {"IDN", "Persik", "=persik/persikkediri"},
    {"IDN", "Sriwijaya", "=sriwijaya/=sriwijayafc/=persijatim/=persijatimjakarta"},
    {"IND", "Bengaluru", "=bengalurufc/=bengaluru/bengalaru"},
    {"IND", "FC Goa", "=fcgoa"},
    {"IND", "Pune", "=pune/=punefc"},
    {"IRN", "Esteghlal", "=esteghlal/esteghlaltehran"},
    {"IRN", "Foolad", "=foolad/fooladkhuzestan/fooladahvaz"},
    {"IRN", "Naft Tehran", "=nafttehran"},
    {"IRN", "PAS", "=pas/pastehran/pasteheran/=paas/paastehran"},
    {"IRN", "Persepolis", "persepolis/piroozi/pirouzi/pirozi"},
    {"IRN", "Saba", "=sabaqom/=saba/sababattery"},
    {"IRN", "Saipa", "=saipa"},
    {"IRN", "Sepahan", "=sepahan"},
    {"IRN", "Shahr Khodro", "shahrkhodro/padideh"},
    {"IRN", "Tractor", "tractorsazi/=tractorfc/teraktor"},
    {"IRQ", "Al-Quwa", "quwa/=aljawiya/=airforce"},
    {"IRQ", "Al-Shorta", "=alshortairq/shortabaghdad/=alshorta/=alshortasc/=shorta/policeclub"},
    {"IRQ", "Al-Zawraa", "zawra"},
    {"IRQ", "Erbil", "erbil/arbil/arbeel"},
    {"JOR", "Al-Faisaly", "faisaly/faysaly/faisali"},
    {"JOR", "Al-Hussein", "=alhussein"},
    {"JOR", "Al-Wehdat", "wehdat/wihdat/wahdat"},
    {"JOR", "Shabab Al-Ordon", "shababalordon/=alordon"},
    {"JPN", "Cerezo", "cerezoosaka"},
    {"JPN", "FC Tokyo", "=fctokyo"},
    {"JPN", "Gamba", "gambaosaka"},
    {"JPN", "Hiroshima", "sanfrecce"},
    {"JPN", "Jubilo", "jubiloiwata"},
    {"JPN", "Kashima", "kashimaantlers"},
    {"JPN", "Kashiwa", "kashiwareysol"},
    {"JPN", "Kawasaki", "kawasakifrontale"},
    {"JPN", "Kobe", "visselkobe"},
    {"JPN", "Kofu", "ventforet"},
    {"JPN", "Kyoto", "kyotosanga/kyotopurple/=kyoto"},
    {"JPN", "Machida", "machidazelvia"},
    {"JPN", "Nagoya", "nagoyagrampus"},
    {"JPN", "Sendai", "vegalta"},
    {"JPN", "Shimizu", "shimizuspulse"},
    {"JPN", "Urawa", "urawareddiamonds/=urawareds"},
    {"JPN", "Yokohama Marinos", "yokohamafmarinos/yokohamamarinos"},
    {"KOR", "Busan", "busanipark/busanlpark/busanicons/pusanicons"},
    {"KOR", "Daegu", "=daegufc"},
    {"KOR", "Daejeon", "daejeonhana/daejeoncitizen/taejoncitizen/taejeoncitizen"},
    {"KOR", "FC Seoul", "=fcseoul/anyanglg"},
    {"KOR", "Gangwon", "=gangwonfc/gangwonfootballclub"},
    {"KOR", "Gwangju", "=gwangjufc"},
    {"KOR", "Gyeongnam", "gyeongnamfc"},
    {"KOR", "Incheon", "incheonunited"},
    {"KOR", "Jeju", "jejuunited/jejusk/bucheonsk/puchonsk"},
    {"KOR", "Jeonbuk", "jeonbukhyundai/chonbukhyundai/chunbukhyundai"},
    {"KOR", "Jeonnam", "jeonnamdragons/chunnamdragons/chonnamdragons"},
    {"KOR", "Pohang", "pohangsteelers"},
    {"KOR", "Seongnam", "seongnamilhwa/seongnamfc/songnamilhwa/sungnamilhwa"},
    {"KOR", "Suwon Bluewings", "suwonsamsung/suwonbluewings"},
    {"KOR", "Ulsan", "=ulsan/ulsanhyundaihorang/ulsanhd"},
    {"KSA", "Al-Ahli Jeddah", "=alahliksa/alahlijedda"},
    {"KSA", "Al-Ettifaq", "ettifaq/ittifaq"},
    {"KSA", "Al-Fayha", "fayha/faiha/feiha"},
    {"KSA", "Al-Hilal", "=alhilalksa"},
    {"KSA", "Al-Ittihad", "=alittihadksa/=ittihadclub/alittihadjedda"},
    {"KSA", "Al-Nassr", "nassr/=alnasrksa/=alnasr/alnasrriyad"},
    {"KSA", "Al-Qadsiah", "qadsiah/qadisiya"},
    {"KSA", "Al-Shabab", "=alshababksa"},
    {"KSA", "Al-Taawoun", "taawoun/taawon/taawun"},
    {"KSA", "Al-Wehda", "wehda/wahdamecca/wahdamekka/=alwahdaksa"},
    {"KUW", "Al-Arabi", "=alarabikuw/alarabisc"},
    {"KUW", "Al-Qadisiya", "qadisiya/qadsia"},
    {"KUW", "Al-Salmiya", "salmiya/salimiya"},
    {"KUW", "Kuwait SC", "=kuwaitsc/=alkuwaitsc/=alkuwait/=kuwait"},
    {"LIB", "Ansar", "=alansarlib/=alansar/=alansarfc/=ansar"},
    {"LIB", "Nejmeh", "nejmeh"},
    {"MAS", "Johor", "johordarul/=johorfc/johorfootballclub/=johorfa/=darultakzim"},
    {"MAS", "Kedah", "=kedah/=kedahfa/kedahdarulaman"},
    {"MAS", "Perak", "=perak/=perakfa/=perakfc/peraktbg"},
    {"MAS", "Selangor", "=selangor/=selangorfc/=selangorfa"},
    {"MDV", "Club Valencia", "clubvalencia/valenciamdv"},
    {"MYA", "Shan United", "shanunited/kanbawza"},
    {"MYA", "Yadanarbon", "yadanarbon/yadanarpon"},
    {"OMA", "Al-Nahda", "nahda"},
    {"OMA", "Al-Nasr", "=alnasroma/=alnassroma/=alnassromn"},
    {"OMA", "Al-Seeb", "seeb"},
    {"PHI", "Cebu", "=cebufc/dynamicherbcebu"},
    {"PHI", "Ceres", "ceres/unitedcity"},
    {"PHI", "Global", "=globalfc/=global/globalcebu"},
    {"PLE", "Al-Aqsa", "=alaqsa/aqsa"},
    {"PLE", "Al-Quds", "hilalalquds/alqudshilal"},
    {"QAT", "Al-Ahli", "=alahliqat"},
    {"QAT", "Al-Arabi", "=alarabiqat"},
    {"QAT", "Al-Rayyan", "=alrayyan/=rayyan"},
    {"QAT", "Al-Sadd", "=alsadd"},
    {"QAT", "Al-Sailiya", "sailiya/siliya"},
    {"QAT", "Al-Wakrah", "wakra"},
    {"QAT", "El Jaish", "eljaish/=aljaishqat/=aljaish"},
    {"QAT", "Gharafa", "gharafa/=alittihadqat"},
    {"QAT", "Lekhwiya", "lekhwiya/duhail"},
    {"QAT", "Qatar SC", "=qatarsc/=qatarclub"},
    {"SIN", "Home United", "homeunited/lioncity"},
    {"SIN", "Lion City", "lioncity/homeunited"},
    {"SIN", "Singapore Armed Forces", "singaporearmedforces/=warriors/=warriorsfc"},
    {"SIN", "Warriors", "singaporearmedforces/=warriors/=warriorsfc"},
    {"SRI", "Air Force", "airforce"},
    {"SYR", "Al-Ittihad", "=alittihadsyr"},
    {"SYR", "Al-Jaish", "aljaish"},
    {"SYR", "Al-Karamah", "karama"},
    {"SYR", "Al-Wahda", "=alwahdasyr/alwahdasyria"},
    {"THA", "BEC Tero", "bectero/policetero"},
    {"THA", "BG Pathum", "bgpathum/bangkokglass"},
    {"THA", "Bangkok Glass", "bangkokglass/bgpathum"},
    {"THA", "Bangkok University", "bangkokuniversity/bangkokunited/bangkokutd"},
    {"THA", "Buriram", "buriram/burinam"},
    {"THA", "Chonburi", "=chonburi/=chonburifc/chonburisanibat"},
    {"THA", "Krung Thai", "krungthai/bangkokglass"},
    {"THA", "Muangthong", "muangthong"},
    {"THA", "Osotsapa", "osotsapa/osotspa/osothsapa"},
    {"THA", "PEA", "buriram/burinam/provincialelectric"},
    {"THA", "Port FC", "=portfc/thaiport/portauthority"},
    {"TJK", "Istiklol", "istiklol/istiqlol/esteghlal"},
    {"TJK", "Khujand", "khujand/khodzhent"},
    {"TJK", "Ravshan", "ravshankul"},
    {"TKM", "Ahal", "=ahal/=ahalft/=ahalfk/fkahal"},
    {"TKM", "Kopetdag", "kopetdag"},
    {"UAE", "Al-Ahli Dubai", "shababalahli/alahlidubai/=alahliuae/=alshababalarabiclub"},
    {"UAE", "Al-Ain", "=alain/=alainfc/=alainscc"},
    {"UAE", "Al-Jazira", "aljaziraabudhabi/=aljazira/=aljaziraclub/=aljazirauae/=aljazeerauae"},
    {"UAE", "Al-Nasr", "=alnasruae/=alnasrsc/=alnassruae"},
    {"UAE", "Al-Shabab", "=alshababuae/=alshababalarabiclub/=alshababalarabi"},
    {"UAE", "Al-Wahda", "=alwahdauae"},
    {"UAE", "Al-Wasl", "wasl"},
    {"UAE", "Baniyas", "baniyas"},
    {"UAE", "Emirates", "emirates"},
    {"UAE", "Sharjah", "=sharjah/=alsharjah"},
    {"UZB", "AGMK", "agmk/olmaliq/almalyk"},
    {"UZB", "Andijon", "=fkandijon/=fcandijon/=andijon/andizhan/andijan"},
    {"UZB", "Bunyodkor", "bunyodkor/kuruvchi/quruvchi"},
    {"UZB", "Lokomotiv", "lokomotivtashkent"},
    {"UZB", "Mashal", "mashalm"},
    {"UZB", "Nasaf", "nasafq/nasafk"},
    {"UZB", "Navbahor", "=navbahor/navbahornamangan/navbakhor"},
    {"UZB", "Neftchi", "neftchi/neftchy/neftci"},
    {"VIE", "Binh Dinh", "binhdinh"},
    {"VIE", "Binh Duong", "binhduong"},
    {"VIE", "Cong An", "conganhanoi"},
    {"VIE", "Da Nang", "shbdanang/=danang/quangnamdanang"},
    {"VIE", "Haiphong", "=haiphong/=haiphongfc/vicemhaiphong"},
    {"VIE", "Hanoi T&T", "hanoitt/=hanoifc/=hanoi/tthanoi/hanoifootbal/=hnfc"},
    {"VIE", "Ho Chi Minh City", "=hochiminhcityfc/=hochiminhcity"},
    {"VIE", "Long An", "longan"},
    {"VIE", "Nam Dinh", "namdinh"},
    {"VIE", "Saigon Port", "saigonport/cangsaigon/cngsaigon"},
    {"VIE", "Viettel", "viettel/thecong"},
    {"YEM", "Al-Ahli", "alahlisana/=alahliyem/ahliclubsana"},
};

static char plain(unsigned char c)
{
    if (c >= 'A' && c <= 'Z') return (char)(c + 32);
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) return (char)c;
    /* Latin-1 letters with a mark, 0xc0 to 0xff. */
    static const char marked[] = "aaaaaa_ceeeeiiii_nooooo__uuuuy__aaaaaa_ceeeeiiii_nooooo__uuuuy_y";
    return c >= 0xc0 && marked[c - 0xc0] != '_' ? marked[c - 0xc0] : 0;
}

void season_afc_plain(const char *name, char *out, size_t n)
{
    size_t at = 0;
    for (; *name && at + 1 < n; name++) {
        char c = plain((unsigned char)*name);
        if (c) out[at++] = c;
    }
    if (n) out[at] = 0;
}

static int ends(const char *s, const char *end)
{
    size_t a = strlen(s), b = strlen(end);
    return a >= b && !strcmp(s + a - b, end);
}

/* A reserve or youth side. */
static int second_side(const char *s)
{
    static const char *const end[] = {" II", "-2", " 2", " B", "(R)", "Reserves", "Academy", "Youth", "Olympic", "Under 21",
                                      "Under 23", "U21", "U23", "U-21", "U-23", "U20", "NextGen", "Future"};
    size_t n = strlen(s);
    while (n && s[n - 1] == ' ') n--;
    char t[64];
    if (n >= sizeof t) n = sizeof t - 1;
    memcpy(t, s, n), t[n] = 0;
    for (size_t i = 0; i < sizeof end / sizeof end[0]; i++)
        if (ends(t, end[i])) return 1;
    return 0;
}

/* The length of the club text at p, to ";" or "|" or the end. */
static size_t club_len(const char *p) { return strcspn(p, ";|"); }

int season_afc_match(const char *code, const char *club, const char *long_name, const char *short_name)
{
    char key[64], a[64], b[64];
    size_t len = club_len(club);
    const char *texts = NULL;
    if (len >= sizeof key || second_side(long_name) || second_side(short_name)) return 0;
    memcpy(key, club, len), key[len] = 0;
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++)
        if (!strcmp(names[i].code, code) && !strcmp(names[i].club, key)) texts = names[i].texts;
    season_afc_plain(long_name, a, sizeof a);
    season_afc_plain(short_name, b, sizeof b);
    char own[64];
    if (!texts) {
        season_afc_plain(strncmp(key, "Al-", 3) ? key : key + 3, own, sizeof own);
        texts = own;
    }
    for (const char *p = texts; *p;) {
        char t[64];
        size_t n = strcspn(p, "/"), whole = *p == '=';
        if (n >= sizeof t) return 0;
        memcpy(t, p + whole, n - whole), t[n - whole] = 0;
        if (whole ? !strcmp(a, t) || !strcmp(b, t) : strstr(a, t) || strstr(b, t)) return 1;
        p += n;
        if (*p == '/') p++;
    }
    return 0;
}

/* The club list of a nation in a row text, or NULL. */
static const char *nation_in(const char *text, const char *code)
{
    for (const char *p = text; p; p = strchr(p, '|') ? strchr(p, '|') + 1 : NULL)
        if (!strncmp(p, code, 3) && p[3] == ' ') return p + 4;
    return NULL;
}

int season_afc_last_year(char cup, const char *code, int y)
{
    int best = 0;
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; i++)
        if (rows[i].cup == cup && rows[i].year <= y && rows[i].year > best && nation_in(rows[i].clubs, code))
            best = rows[i].year;
    return best;
}

const char *season_afc_club(char cup, const char *code, int y, int place)
{
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; i++) {
        if (rows[i].cup != cup || rows[i].year != y) continue;
        const char *p = nation_in(rows[i].clubs, code);
        for (; p && place > 0; place--) {
            p += club_len(p);
            p = *p == ';' ? p + 1 : NULL;
        }
        return p;
    }
    return NULL;
}

int season_afc_clubs(char cup, int y)
{
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; i++) {
        if (rows[i].cup != cup || rows[i].year != y) continue;
        int n = 1;
        for (const char *p = rows[i].clubs; *p; p++) n += *p == ';' || *p == '|';
        return n;
    }
    return 0;
}

int season_afc_cup_place(char cup, const char *code, int y)
{
    /* Japan: the Emperor's Cup winner has the second place, from 2026/27 the place of ACL Two. South Korea: the FA Cup
     * winner the second place, from 2025/26 the place of ACL Two (the qualifying methods on the pages). */
    int two = !strcmp(code, "JPN") ? 2026 : !strcmp(code, "KOR") ? 2025 : 0;
    if (!two) return -1;
    return cup == 'A' ? (y < two ? 1 : -1) : (y >= two ? 0 : -1);
}

char season_afc_moved(const char *code, const char *long_name, const char *short_name, int y)
{
    /* 2011: Al-Ain played the East final of the qualifying. 2012 and 2013: Bunyodkor was in an East group. */
    /* F385: the club of India played the West final of the qualifying of 2009 (Sharjah v Dempo), 2010 (Al-Wahda v
     * Churchill Brothers) and 2011 (Al-Sadd v Dempo), though India is an East nation until 2016 (0x40b950). */
    if (y >= 2008 && y <= 2010 && !strcmp(code, "IND")) return 'W';
    if (y == 2010 && !strcmp(code, "UAE") && season_afc_match("UAE", "Al-Ain", long_name, short_name)) return 'E';
    if ((y == 2011 || y == 2012) && !strcmp(code, "UZB") && season_afc_match("UZB", "Bunyodkor", long_name, short_name))
        return 'E';
    return 0;
}
