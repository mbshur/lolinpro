unsigned long milis100;
int degisecekno = -100;


int satirsayisip;

bool ifkiyas[5];
bool vevar[5];
bool ifsonuc;
uint8_t kiyassayisi;
String parantezici;
int aktifpinno;

u_int8_t susluparantezsayisi = 0;
String ptm;

bool standartprogram = false;
bool altProgramIptalBayragi = false;  // Standart programdan gelen anlık DUR emri için

String PROGNOX;

void programrun() {
  standartprogram = true;
  satirsayisip = 0;
  String pdt = programdata;
  pdt.toUpperCase();
  if (pdt.indexOf("ACLTUT") < 0) ACLilanciyim = false;
  pdt = "";
  for (int i = 0; i < 10; i++)  // İLK 10 SAYI 10 PİN İSİM VE DEĞERLERİNİ AL degis degdeg e yaz
  {
    if (programdata.substring(0, 1) == "\n") programdata = programdata.substring(1, programdata.length());  //arada programdata için temizlik yap
    degis[i] = pinname[i];
    bool yildizli;
    if (pinlabel[i].indexOf("*") + 1 == pinlabel[i].length()) yildizli = true;
    else yildizli = false;
    if (yildizli == false) degdeg[i] = PinState[i];
    else {
      if (PinState[i] == "1") degdeg[i] = "0";
      else degdeg[i] = "1";
    }


  }


  if (programdata.length() < 4) return;

  // timer değişkenleri için
  if (milis100 < millis()) {
    for (int ii = 0; ii < 10; ii++) {
      if (tmris[ii].length() > 0) {
        if (tmrdeg[ii].toFloat() > 0) {
          tmrdeg[ii] = String(tmrdeg[ii].toFloat() - 1);
        }
      }
    }
    milis100 = millis() + 100;
  }



  progmsg = "";

  programerrorlog = "";
 ptm = programdata + "\n\n";

  // Setup daha önce yapıldıysa doğrudan LOOP: sonrasına atla (DÖNGÜ DIŞINDA!)
  if (setupisOk == true && ptm.indexOf("LOOP:") > -1) {
    ptm = ptm.substring(ptm.indexOf("LOOP:") + 5);
  }

  for (int q = 1; q < 200; q++) {
    int nlPos = ptm.indexOf("\n");
    if (nlPos < 0) break;

    satirp = ptm.substring(0, nlPos);
    ptm = ptm.substring(nlPos + 1); // Her turda ptm'yi mutlaka bir sonraki satıra ilerlet!

    String kontrol = satirp;
    kontrol.trim();
    if (kontrol.length() == 0) continue; // Boş satırları atla

    satirsayisip += 1;

    // İlk kez LOOP: satırına gelindiyse setupisOk bayrağını aç ve bu satırı atla
    if (kontrol.indexOf("LOOP:") > -1) {
      setupisOk = true;
      continue;
    }

    satirislem();
    yield();
  }






























  // en son işlem burası //////////////////////////////////

  if (ACL.toInt() < 6) {
    if (eACL.toInt() != ACL.toInt()) {
      for (int sta = 0; sta < 10; sta++) {
        if (acilseviyesi[sta] != " ") {
          String pinmodesta = pinmode[sta];
          pinmodesta.toUpperCase();
          if (pinmodesta.indexOf("OU") == 0) {
            if (ACL.toInt() > acilseviyesi[sta].toInt()) {
              acildeyim[sta] = true;
            } else acildeyim[sta] = false;
          }
        }
      }
      eACL = ACL;
    }
  }
  standartprogram = false;
}

void satirislem() {
  String satiruppercase = satirp;
  satiruppercase.toUpperCase();
  satiruppercase.trim();
  //Serial.println("SATIRIM:" + satiruppercase);
  if (satiruppercase.indexOf("\n") == 0)return;
  if (satiruppercase.indexOf("//") == 0) return;

  if (satiruppercase.indexOf("TMR ") == 0) timertanitimi();
  else if (satiruppercase.indexOf("DEG ") == 0) degiskentanitimi();
  else if (satiruppercase.indexOf("PIN ") == 0) pinatama();
    // else if (satiruppercase.indexOf("MQC ") == 0) mqttcihaztanitimi();
  else if (satiruppercase.indexOf("IFBET") == 0) gotoifbet();
  else if (satiruppercase.indexOf("IF") == 0) gotoif();

    // else if (satiruppercase.indexOf("RXTX") == 0 && !rxtxvar) rxtxsetup(satiruppercase);
  else if (satiruppercase.indexOf("ACLTUT") == 0) ACLilanciyim = true;

  else if (satiruppercase.indexOf(";") > -1) {
    ifparantezdisi(satiruppercase, satirsayisip);
  } else return;
  // ????????????????????????????????????????????? sonra ne yaparız bilmem
}


void pinatama() {
  String satir = satirp;
  satir.trim();
  if (satir.length() > 4) satir = satir.substring(4);
  if (satir.endsWith(";")) satir = satir.substring(0, satir.length() - 1);
  satir.trim();

  String parca[7] = {"", "", "", "0", "0", "1", ""};
  int pIdx = 0;
  while (satir.length() > 0 && pIdx < 7) {
    int ayrac = satir.indexOf('|');
    if (ayrac == -1) {
      parca[pIdx] = satir;
      break;
    }
    parca[pIdx] = satir.substring(0, ayrac);
    satir = satir.substring(ayrac + 1);
    pIdx++;
  }

  String pAd = parca[0];
  pAd.trim();
  pAd.toUpperCase();

  int fizikselPin = getGPIOPin(pAd);
  if (fizikselPin == -1) {
    programerrorlog += "Gecersiz Pin: " + pAd + "\n";
    return;
  }

  int idx = -1;
  if (pAd == "A0") {
    idx = 9;
  } else if (pAd.startsWith("D") && pAd.length() == 2) {
    int dNo = pAd.substring(1).toInt();
    if (dNo >= 0 && dNo <= 8) idx = dNo;
  } else {
    for (int i = 0; i < 9; i++) {
      if (pinname[i] == "" || pinname[i] == pAd) { idx = i; break; }
    }
  }

  if (idx == -1) {
    programerrorlog += "Pin Slotu Dolu/Hatali: " + pAd + "\n";
    return;
  }

  Pin[idx]           = fizikselPin;
  pinname[idx]       = pAd;
  pinmode[idx]       = parca[1]; pinmode[idx].trim();       pinmode[idx].toUpperCase();
  pinsignaltype[idx] = parca[2]; pinsignaltype[idx].trim(); pinsignaltype[idx].toUpperCase();
  pinminvalue[idx]   = parca[3]; pinminvalue[idx].trim();
  pinval[idx]        = parca[4]; pinval[idx].trim();
  pinmaxvalue[idx]   = parca[5]; pinmaxvalue[idx].trim();
  pinlabel[idx]      = (parca[6] != "") ? parca[6] : pAd;
  pinlabel[idx].trim();

  if (PinState[idx] == "") PinState[idx] = pinval[idx];
  degis[idx]  = pAd;
  degdeg[idx] = PinState[idx];

  if (pinmode[idx] == "OUT") {
    pinMode(Pin[idx], OUTPUT);
    if (pinsignaltype[idx] == "DIG") {
      digitalWrite(Pin[idx], (PinState[idx] == "1") ? HIGH : LOW);
    } else if (pinsignaltype[idx] == "PWM") {
      analogWrite(Pin[idx], PinState[idx].toInt());
    }
  } else if (pinmode[idx] == "INP") {
    if (pAd != "A0") pinMode(Pin[idx], INPUT);
  }
}

void timertanitimi() {
  for (int ii = 0; ii < 10; ii++) {
    if (satirp.indexOf("=") > 0) {

      if (tmris[ii] == satirp.substring(4, satirp.indexOf("="))) {
        break;
      }

      if (tmris[ii] == "" || tmris[ii] == "null") {
        String tmrstr = satirp;
        tmris[ii] = tmrstr.substring(4, tmrstr.indexOf("="));
        tmrdeg[ii] = tmrstr.substring(tmrstr.indexOf("=") + 1, tmrstr.indexOf(";"));
        break;
      }
    } else {
      progmsg += "TMR hatası. TMR TIMER1=10; şeklinde olmalı. satır no: " + (String)satirsayisip + " komut: " + satirp + "\n";
    }
  }
}



void degiskentanitimi() {
  //Serial.println("degisken tanımına gelen satirp:" + satirp);
  for (int ii = 11; ii < 31; ii++) {
    if (satirp.indexOf("=") > 0) {
      if (degis[ii] == "" || degis[ii] == "null" || degis[ii] == satirp.substring(4, satirp.indexOf("="))) {
        String degisdegdeg = satirp;
        degis[ii] = degisdegdeg.substring(4, degisdegdeg.indexOf("="));
        degdeg[ii] = degisdegdeg.substring(degisdegdeg.indexOf("=") + 1, degisdegdeg.indexOf(";"));
        //Serial.print("[ii]:" + String(ii) + " degis[ii]:" + degis[ii] + " degdeg[ii]:" + degdeg[ii]);
        break;
      }
    } else {
      progmsg += "DEG hatası. DEG SAYI1=1; şeklinde olmalı. satır no: " + (String)satirsayisip + " komut: " + satirp + "\n";
    }
  }
}


/*
void mqttcihaztanitimi() {
  //Serial.println("FBCihaz tanıtımı");
  for (int ii = 0; ii < 6; ii++) {
    if (satirp.indexOf("=") > 5) {
      if (mqc[ii] == "" || mqc[ii] == "null" || mqc[ii] == satirp.substring(4, satirp.indexOf("="))) {
        String mqcvemqcyol = satirp;
        mqc[ii] = mqcvemqcyol.substring(4, mqcvemqcyol.indexOf("="));
        mqcyol[ii] = mqcvemqcyol.substring(mqcvemqcyol.indexOf("=") + 1, mqcvemqcyol.indexOf(";"));
        break;
      }
    } else {
      progmsg += "mqc hatası. mqc mq1=/yol/cihaz; şeklinde olmalı. satır no: " + (String)satirsayisip + " komut: " + satirp + "\n";
    }
  }
}
*/


bool paranteziciislem(String parantezi) {
  String sol = "";
  String sag = "";
  String solstate;
  //Serial.println(parantezi);
  bool ifsonucu = false;

  int op = 0;
  if (parantezi.indexOf("==") > -1) {
    op = 1;
    sol = parantezi.substring(0, parantezi.indexOf("=="));
    sag = parantezi.substring(parantezi.indexOf("==") + 2, parantezi.length());
  } else if (parantezi.indexOf(">=") > -1) {
    op = 2;
    sol = parantezi.substring(0, parantezi.indexOf(">="));
    sag = parantezi.substring(parantezi.indexOf(">=") + 2, parantezi.length());
  } else if (parantezi.indexOf(">") > -1) {
    op = 3;
    sol = parantezi.substring(0, parantezi.indexOf(">"));
    sag = parantezi.substring(parantezi.indexOf(">") + 1, parantezi.length());
  } else if (parantezi.indexOf("<=") > -1) {
    op = 4;
    sol = parantezi.substring(0, parantezi.indexOf("<="));
    sag = parantezi.substring(parantezi.indexOf("<=") + 2, parantezi.length());
  } else if (parantezi.indexOf("<") > -1) {
    op = 5;
    sol = parantezi.substring(0, parantezi.indexOf("<"));
    sag = parantezi.substring(parantezi.indexOf("<") + 1, parantezi.length());
  } else if (parantezi.indexOf("!=") > -1) {
    op = 6;
    sol = parantezi.substring(0, parantezi.indexOf("!="));
    sag = parantezi.substring(parantezi.indexOf("!=") + 2, parantezi.length());
  } else {
    programerrorlog += "if kiyaslama isareti uygun degil '==,>=,>,<,<=,!=' kullanin. Satir:" + String(satirsayisip) + "\n";
  }

  sol.trim();
  sag.trim();

  sol = sagsolicimatislem(sol);
  sag = sagsolicimatislem(sag);

  if (sol == "") { programerrorlog += "Kiyaslamada sol taraf bos! Satir:" + String(satirsayisip) + "\n"; }
  if (sag == "") { programerrorlog += "Kiyaslamada sag taraf bos! Satir:" + String(satirsayisip) + "\n"; }
  if (programerrorlog != "") return false;

  aktifpinno = -100;


  if (sol.equalsIgnoreCase("ACL")) {
    solstate = ACL; aktifpinno = -10;
  } else {
    bool tempvar = false;
    bool humvar = false;
    if (sol.indexOf("t") > 0) tempvar = true;
    if (sol.indexOf("h") > 0) humvar = true;

    if (tempvar == false && humvar == false) {
      String SOLL = sol;
      SOLL.toUpperCase();

      for (int pinbul = 0; pinbul < 10; pinbul++) {
        if (SOLL == degis[pinbul]) {
          solstate = degdeg[pinbul];
          aktifpinno = pinbul;
          break;
        }
      }

      for (int pb = 11; pb < 31; pb++) {
        if (SOLL == degis[pb]) {
          solstate = degdeg[pb];
          if (SOLL == "PROGNO") PROGNOX = solstate;
          aktifpinno = -10;
          break;
        }
      }
    } else {
      if (tempvar == true || humvar == true) sol = sol.substring(0, sol.length() - 1);
      for (int pinbul = 0; pinbul < 10; pinbul++) {
        String SOLL = sol;
        SOLL.toUpperCase();
        if (SOLL == (degis[pinbul])) {
          if (pinsignaltype[pinbul].indexOf("DHT") > -1) {
            if (tempvar == true) {
              if (degdeg[pinbul].indexOf("t") > -1) solstate = degdeg[pinbul].substring(1, degdeg[pinbul].indexOf("h"));
              else solstate = "200";
            } else {
              if (degdeg[pinbul].indexOf("h") > -1) solstate = degdeg[pinbul].substring(degdeg[pinbul].indexOf("h") + 1, degdeg[pinbul].length());
              else solstate = "200";
            }
            aktifpinno = pinbul;
            break;
          } else {
            programerrorlog += sol + " pininin, pinsignal type DHT değil. Satir No: " + String(satirsayisip) + " \n";
            return false;
          }
        }
      }
    }
  }

  // --- ⏱️ SİZİN ORİJİNAL ZAMANLAYICI (TIMER) KONTROLÜNÜZ ---
  String* aktifTmrIsim = standartprogram ? tmris : utmris;
  String* aktifTmrDegerDizi = standartprogram ? tmrdeg : utmrdeg;

  for (int ii = 0; ii < 11; ii++) {
    if (sol == aktifTmrIsim[ii]) {
      solstate = aktifTmrDegerDizi[ii];
      aktifpinno = -10;
      aktifTmrDeger = &aktifTmrDegerDizi[ii];
    }
  }

  // Tanımsızlık hatası emniyet kemeri
  if (!sol.equalsIgnoreCase("ACL") && aktifpinno == -100) {
    programerrorlog += "if satır içi soldaki tanimli degil " + sol + " Satir:" + String(satirsayisip) + "\n";
    return false;
  }

  // --- 🧮 MATEMATİKSEL KIYASLAMALAR ---
  float solFloat = solstate.toFloat();
  float sagFloat = sag.toFloat();


  if (op == 1) {  // ==
    ifsonucu = (solFloat == sagFloat);
  } else if (op == 2) {  // >=
    ifsonucu = (solFloat >= sagFloat);
  } else if (op == 3) {  // >
    ifsonucu = (solFloat > sagFloat);
  } else if (op == 4) {  // <=
    ifsonucu = (solFloat <= sagFloat);
  } else if (op == 5) {  // <
    ifsonucu = (solFloat < sagFloat);
  } else if (op == 6) {  // !=
    ifsonucu = (solFloat != sagFloat);
  }

  // Test takibi için seri port izleme logu
  //Serial.printf("[uprog-if] Canli Kiyaslama -> Sol (%s): %.2f | Sag: %.2f -> Sonuc: %s\n",
  //              sol.c_str(), solFloat, sagFloat, ifsonucu ? "TRUE" : "FALSE");

  //Serial.print("soldeğişken: " + sol + " değeri:" + solFloat + " __ ");
 // Serial.println("sağdeğişken: " + sag + " değeri:" + sagFloat  + " ifsonuc:" + ifsonucu ? "TRUE" : "FALSE");

  return ifsonucu;
}


void gotoifbet() {
  String sat = satirp;
  if (sat.indexOf("(") < 1) { programerrorlog += "if ten sonra ( işareti olmalı. Satır:" + (String)satirsayisip + "\n"; }
  if (sat.indexOf(")") < 1) { programerrorlog += "if te ) kapatılmamış." + (String)satirsayisip + "\n"; }
  if (programerrorlog != "") return;
  String parantezici = sat.substring(sat.indexOf("(") + 1, sat.indexOf(")"));
  parantezici.replace(" ", "");

  String paici = "";

  if (parantezici.indexOf(",") > -1) {
    int virgulyeri = parantezici.indexOf(",");
    if (virgulyeri < 0) {
      programerrorlog += "ifbet yazılım hatası IFBET(....., ? DEGER2, DEGER3) virgul bulunamadı. Satır:" + (String)satirsayisip + "\n";
      satirp = "";
      return;
    }
    String ilkdeger = parantezici.substring(0, virgulyeri);
    parantezici = parantezici.substring(virgulyeri + 1, parantezici.length());
    virgulyeri = parantezici.indexOf(",");
    if (virgulyeri < 0) {
      programerrorlog += "ifbet yazılım hatası IFBET(....., .....? DEGER3) virgul bulunamadı. Satır:" + (String)satirsayisip + "\n";
      satirp = "";
      return;
    }
    String ikincideger = parantezici.substring(0, virgulyeri);
    parantezici = parantezici.substring(virgulyeri + 1, parantezici.length());
    if (parantezici.length() < 1) {
      programerrorlog += "ifbet yazılım hatası IFBET(....., ....., DEGER3) DEGER3 bulunamadı. Satır:" + (String)satirsayisip + "\n";
      satirp = "";
      return;
    }
    String ucuncudeger = parantezici.substring(0, parantezici.length());

    bool dgbul = false;
    float ilkdegertest;
    float ucuncudegertest;

    for (int bk = 0; bk < 31; bk++) {
      if (ilkdeger == degis[bk]) {
        ilkdegertest = atof(degdeg[bk].c_str());
        dgbul = true;
        break;
      }
    }
    if (dgbul == false) ilkdegertest = atof(ilkdeger.c_str());
    dgbul = false;

    for (int bk = 0; bk < 31; bk++) {
      if (ucuncudeger == degis[bk]) {
        ucuncudegertest = atof(degdeg[bk].c_str());
        dgbul = true;
        break;
      }
    }
    if (dgbul == false) ucuncudegertest = atof(ilkdeger.c_str());

    if (ilkdegertest <= ucuncudegertest) {
      //4,6,7
      // between arasında demek 1. sayı küçükse 3 sayıdan normal yazılım o yüzden arasında if bloğu oluşturulacak
      paici = ilkdeger + "<" + ikincideger + "&&" + ikincideger + "<" + ucuncudeger;
    } else {
      //7,9,2
      // haricinde demek 1. sayı büyük 3. sayı küçük yazılmışsa sıralama test olduğundan haricinde diye bakılacak
      paici = ikincideger + "<" + ilkdeger + "||" + ucuncudeger + "<" + ikincideger;
    }


  } else {
    programerrorlog += "ifbet yazılım hatası IFBET( DEGER1, DEGER2, DEGER3) şeklinde olmalı. Satır:" + (String)satirsayisip + "\n";
    satirp = "";
    return;
  }




  satirp = "IF(" + paici + ")" + satirp.substring(satirp.indexOf(")") + 1, satirp.length());
  gotoif();
}



void gotoif() {

  String satiruppercase = satirp;
  satiruppercase.toUpperCase();
  //Serial.println(satiruppercase);
  String sat = satirp;
  if (sat.indexOf("(") < 1) { programerrorlog += "if ten sonra ( işareti olmalı. Satır:" + (String)satirsayisip + "\n"; }
  if (sat.indexOf(")") < 1) { programerrorlog += "if te ) kapatılmamış." + (String)satirsayisip + "\n"; }
  if (programerrorlog != "") return;
  String parantezici = sat.substring(sat.indexOf("(") + 1, sat.indexOf(")"));
  parantezici.replace(" ", "");
  int kes = 0;
  int kesv = 0;
  int kesy = 0;
  if (parantezici.indexOf("&&") > -1) kesv = parantezici.indexOf("&&");
  if (parantezici.indexOf("||") > -1) kesy = parantezici.indexOf("||");

  if (kesv == 0 && kesy == 0) kes = 0;
  else if (kesv == 0 && kesy > 0) kes = kesy;
  else if (kesv > 0 && kesy == 0) kes = kesv;
  else if (kesv > 0 && kesy > 0) {
    if (kesv < kesy) kes = kesv;
    else kes = kesy;
  }


  //Serial.print("kes >>>>: ");      Serial.println(kes);
  ifsonuc = false;
  if (kes == 0) ifsonuc = paranteziciislem(parantezici);
  else {

    bool sonis = false;
    ifsonuc = false;
    for (int j = 1; j < 5; j++) {
      kes = 0;
      kesv = 0;
      kesy = 0;
      vevar[j] = false;
      ifkiyas[j] = false;
      if (parantezici.indexOf("&&") > -1) kesv = parantezici.indexOf("&&");
      if (parantezici.indexOf("||") > -1) kesy = parantezici.indexOf("||");
      if (kesv == 0 && kesy == 0) kes = 0;
      else if (kesv == 0 && kesy > 0) {
        kes = kesy;
      } else if (kesv > 0 && kesy == 0) {
        kes = kesv;
        vevar[j] = true;
      } else if (kesv > 0 && kesy > 0) {
        if (kesv < kesy) {
          kes = kesv;
          vevar[j] = true;
        }
        if (kesv > kesy) {
          kes = kesy;
          vevar[j] = false;
        }
      }


      String isyap;
      if (kes > 0) {
        isyap = parantezici.substring(0, kes);
        parantezici = parantezici.substring(kes + 2, parantezici.length());
      } else {
        isyap = parantezici;
        sonis = true;
      }

      ifkiyas[j] = paranteziciislem(isyap);

      kiyassayisi = j;
      if (sonis == true) break;
    }


    for (int ki = 1; ki < kiyassayisi; ki++) {

      if (vevar[ki] == true) {
        if (ifkiyas[ki + 1] == true && ifkiyas[ki] == true) ifkiyas[ki + 1] = true;
        else ifkiyas[ki + 1] = false;
      } else {
        if (ifkiyas[ki + 1] == true || ifkiyas[ki] == true) ifkiyas[ki + 1] = true;
        else ifkiyas[ki + 1] = false;
      }
      ifsonuc = ifkiyas[ki + 1];
    }
  }


  if (ifsonuc == true) {
    ifparantezdisi(satiruppercase, satirsayisip);
    return;
  } else if (standartprogram == true) {
    if (satiruppercase.indexOf("{") > -1) {
      susluparantezsayisi += 1;
      if (satiruppercase.indexOf("}") > -1) susluparantezsayisi -= 1;
    }

    if (susluparantezsayisi > 0) {  //süslü parantez arama başlangıcı
      satirsayisip -= 1;

      for (int q = satirsayisip; q < 200; q++) {
        if (ptm.indexOf("\n") > -1) ptm = ptm.substring(ptm.indexOf("\n") + 1, ptm.length());
        satirp = ptm.substring(0, ptm.indexOf("\n"));
        satirsayisip += 1;
        if (satirp.indexOf("{") > -1) {
          susluparantezsayisi += 1;
        }
        if (satirp.indexOf("}") > -1) {
          susluparantezsayisi -= 1;
        }

        if (ptm.length() < 1) {
          susluparantezsayisi = 0;
          break;
        }

        if (susluparantezsayisi == 0) {
          break;  // son süslüparantezi }
        }
      }
    }
  }
}





void ifparantezdisi(String satiruppercase, int satirsayisip) {
  String yapilacaklar;
  String yapilacakis;
  int yapilacaklarislemsayisi;
  String parantezdisisol;
  String parantezdisisag;
  //String

  satiruppercase.toUpperCase();
  yapilacaklar = satiruppercase;
  if (yapilacaklar.startsWith("IF") && yapilacaklar.indexOf(")") > -1) {
    yapilacaklar = yapilacaklar.substring(yapilacaklar.indexOf(")") + 1);
  }

  yapilacaklar.replace("\n", "");
  String susmu=yapilacaklar;
  susmu.replace(" ", "");
  //Serial.print("susmu:");Serial.println(susmu);
  if (susmu=="{")return;
  if (susmu=="}")return;
  if (yapilacaklar.indexOf("{") > -1) {
    //Serial.print("ptm:");Serial.println(ptm);
    if (yapilacaklar.indexOf("}") > -1)yapilacaklar = yapilacaklar.substring(ptm.indexOf("{") + 1, yapilacaklar.indexOf("}"));
    else yapilacaklar = yapilacaklar.substring(ptm.indexOf("{") + 1, yapilacaklar.length());
    //  Serial.print("yapilacaklar:");
    //  Serial.println(yapilacaklar);
  }


  if (yapilacaklar.indexOf(";") > -1) {



    for (int i = 0; i < 10; i++) {

      if (yapilacaklar.indexOf(" ") == 0) {
        for (int j = 0; j < 200; j++) {
          yapilacaklar = yapilacaklar.substring(1, yapilacaklar.length());
          if (yapilacaklar.indexOf(" ") != 0) break;
        }
      }  //baştaki boşlukları sil


      yapilacakis = yapilacaklar.substring(0, yapilacaklar.indexOf(";"));
      if (yapilacakis.indexOf("{") == 0) yapilacakis = yapilacakis.substring(1, yapilacakis.length());
      yapilacaklarislemsayisi = i;

      // tam burada yapılacak hesabına git
      String yais = yapilacakis;
      yais.toUpperCase();
      if (yais.indexOf("BUZ>") == 0) {
        String pns = yais.substring(yais.indexOf(">") + 1, yais.length());
        play(pns);
        return;
      }

/*
      if (yais.indexOf("MQTT:") == 0) {
        if (habp > 0) {

          int hane = 0;
          if (yapilacakis.indexOf("=") > -1) {

            String mqyoltmp = yapilacakis.substring(5, yapilacakis.indexOf("="));

            for (int ii = 0; ii < 6; ii++) {

              if (mqc[ii] == mqyoltmp) {
                mqyoltmp = mqcyol[ii];
                break;
              }
              if (mqc[ii] == "" || mqc[ii] == "null") break;
            }

            String mdegisenlertmp = yapilacakis.substring(yapilacakis.indexOf("=") + 1, yapilacakis.length());
            String degisenmqtmp = YOL + "/" + esphostname + "=" + mdegisenlertmp + ",";

            String ACLtmp = "";
            if (degisenmqtmp.indexOf("ACL:") > -1) {
              ACLtmp = degisenmqtmp.substring(degisenmqtmp.indexOf("ACL:") + 4, degisenmqtmp.length());
              if (ACLtmp.indexOf(",") > 0) ACLtmp = ACLtmp.substring(0, ACLtmp.indexOf(","));
              if (ACLtmp.indexOf(";") > 0) ACLtmp = ACLtmp.substring(0, ACLtmp.indexOf(";"));
              if (ACLtmp.toInt() != ACL.toInt()) { ACL = ACLtmp; }
            }


            for (int y = 1; y < 6; y++) {

              if (mqyoltmp == mqyol[y]) {
                if (degisenmq[y] != "" && degisenmqtmp == degisenmq[y]) {

                  return;
                } else {
                  hane = y;
                  break;
                }
              }

              if (mqyol[y] == "") {
                hane = y;
                break;
              }
            }

            if (habp == 1 || habp == 2) mqttsend(mqyoltmp, degisenmqtmp);
            mqyol[hane] = mqyoltmp;
            degisenmq[hane] = degisenmqtmp;
            delay(1);
          }
        }
      } else if (yais.indexOf("HTTP:") == 0) {
        htyolla = yapilacakis.substring(0, yapilacakis.indexOf(";"));
        httpgonder();
        delay(50);
      } else {

        */
        yapilacakis.replace(" ", "");
        if (yapilacakis.indexOf("}") != 0 || yapilacakis.indexOf(";")>-1) yap(yapilacakis, yapilacaklarislemsayisi);
      //}

      yapilacaklar = yapilacaklar.substring(yapilacaklar.indexOf(";") + 1, yapilacaklar.length());
      if (yapilacaklar.length() < 1) { break; }
    }
  } else {
    if(yapilacaklar.lastIndexOf(")")+1 == yapilacaklar.length())return;
    if (yapilacaklar.length() > 3) {
      programerrorlog += (String)satirsayisip + ". satırda / satır sonunda ';' unutulmuş." + yapilacaklar + "\n";
      return;
    }
  }
}

void yap(String yapilacakis, int islemno) {

  String noktalivirgulekadar = yapilacakis;
  String dsol = noktalivirgulekadar.substring(0, noktalivirgulekadar.indexOf("="));
  if (dsol.indexOf("{") > -1) dsol = dsol.substring(dsol.indexOf("{") + 1, dsol.length());
  dsol.toUpperCase();
  String dsag = noktalivirgulekadar.substring(noktalivirgulekadar.indexOf("=") + 1, noktalivirgulekadar.indexOf(";"));
  aktifpinno = -100;


  String* aktifTmrIsim = standartprogram ? tmris : utmris;
  String* aktifTmrDeger = standartprogram ? tmrdeg : utmrdeg;

  for (int ii = 0; ii < 10; ii++) {
    // void yap içinde aranan sol taraf değişkeni 'dsol'dur
    if (dsol == aktifTmrIsim[ii]) {

      // 🎯 KRİTİK DÜZELTME: Geçici solstate yerine doğrudan dizinin hafızasına yazıyoruz!
      aktifTmrDeger[ii] = dsag;

      return;  // Atama yapıldı, fonksiyondan güvenle çıkabiliriz
    }
  }

  dsol.replace(" ","");
  dsag.replace(" ","");

/*
  if(dsol=="BEKLE")
  {
    if(dsag=="1" && waiting==false) {
      waiting=true;
      unoSerial.println("WA!T");
    }

    if(dsag=="0" && waiting==true){
      waiting=false;
      unoSerial.println("go!ng");
    }
    return;
  }
*/

  if (dsol == "ACL") {
    ACL = dsag;
    return;
  }

/*
  // void yap(String yapilacakis, int islemno) fonksiyonunun içi:
  if (dsol == "DUR") {
    // 🎯 GÜVENLİK SİGORTASI: Eğer alt program zaten çalışmıyorsa (false ise)
    // boşu boşuna işlem yapma, log basma ve fonksiyonu hemen terk et!
    if (altDosyaCalisiyor == false) {
      return;
    }

    // Eğer alt program o sırada AKTİF olarak çalışıyorsa kesme işlemlerini yap:
    altProgramIptalBayragi = true;
    ualtprogdur();

    dsol = "";
    satirp = "";
    yield();
    return;
  }
*/




  for (int indis = 0; indis < 31; indis++)  // her islem için döngü
  {

    if (indis >= 0 && indis < 10) {
      if (dsol == degis[indis]) {
        degdeg[indis] = dsag;
        PinState[indis] = dsag;
        pinuygula(); // 🎯 Fiziksel pini (LED / Röle / PWM) o salisede günceller!
        if (indis < 10 && ePinState[indis] != PinState[indis]) psco = true;
        progmsg += (String)satirsayisip + " satır>" + yapilacakis + " degisti.<br>";
        aktifpinno = -10;
      }
    }

    // if (isAlpha(B.charAt(0))) {}
    /*
Bu arada ileride aklına gelirse:

C++
char op = '+';

yerine operatörü de tek karakter olarak tutup

C++
switch(op)
{
case '+':
case '-':
case '*':
case '/':
}

yaparsan çarpma ve bölmeyi eklemek de 5 dakika sürer.
*/

    // 🎯 DEĞİŞKENLERİ TUTAN VE MATEMATİKSEL İŞLEM YAPABİLEN SIFIR HATALI KISIM
    if (indis >= 10 && indis < 31) {


      if (dsol == degis[indis]) {

        // ➕ ARTTIRMA İŞLEMİ DÜZELTMESİ (Örn: I=I+1;)
        char op = 0;

        if (dsag.indexOf("+") > 0) op = '+';
        else if (dsag.indexOf("-") > 0) op = '-';
        else if (dsag.indexOf("*") > 0) op = '*';
        else if (dsag.indexOf("/") > 0) op = '/';
        else if (dsag.indexOf("^") > 0) op = '^';
        else if (dsag.indexOf("%") > 0) op = '%';

        if (op != 0) {
          int opPos = dsag.indexOf(op);

          String solDegisken = dsag.substring(0, opPos);
          String sagDegisken = dsag.substring(opPos + 1);

          solDegisken.trim();
          sagDegisken.trim();

          if (solDegisken.length() > 0 && isAlpha(solDegisken.charAt(0))) {
            for (int sl = 0; sl < 31; sl++) {
              if (degis[sl] == solDegisken) {
                solDegisken = degdeg[sl];
                break;
              }
            }
          }

          if (sagDegisken.length() > 0 && isAlpha(sagDegisken.charAt(0))) {
            for (int sa = 0; sa < 31; sa++) {
              if (degis[sa] == sagDegisken) {
                sagDegisken = degdeg[sa];
                break;
              }
            }
          }

          float solsayi = atof(solDegisken.c_str());
          float sagsayi = atof(sagDegisken.c_str());
          float sonuc = 0;

          switch (op) {
            case '+':
              sonuc = solsayi + sagsayi;
              /*Serial.print("sonuc:");
              Serial.print(sonuc);
              Serial.print("= solsayi:");
              Serial.print(solsayi);
              Serial.print("+");
              Serial.print("sagsayi:");
              Serial.println(sagsayi);
              */
              break;

            case '-':
              sonuc = solsayi - sagsayi;
              break;

            case '*':
              sonuc = solsayi * sagsayi;
              break;

            case '/':
              if (sagsayi != 0)
                sonuc = solsayi / sagsayi;
              else {
                programerrorlog += "Sifira bolme hatasi. Satir:" + String(satirsayisip) + "\n";
                return;
              }
              break;
            case '^':
              sonuc = pow(solsayi, sagsayi);
              break;
            case '%':
              if ((int)sagsayi != 0)
                sonuc = (int)solsayi % (int)sagsayi;
              else {
                programerrorlog += "Mod sifira bolunemez. Satir:" + String(satirsayisip) + "\n";
                return;
              }
              break;
          }
          degdeg[indis] = String(sonuc);
        } else {
          degdeg[indis] = dsag;
        }

        progmsg += (String)satirsayisip + " satır>" + yapilacakis + " degisti.<br>";
        Serial.printf_P(PSTR("[Dinamik Matematik] %s yeni degeri: %s\n"), degis[indis].c_str(), degdeg[indis].c_str());
        aktifpinno = -10;
        break;
      }
    }


    // 0-10  PİN     11-20 degisken
  }

/*
  if (dsol == "RUN" || dsol == "TX>") {
    String bilesen_ani = dsag;
    bilesen_ani.trim();

    String altSenaryoYolu = "/_" + bilesen_ani + ".txt";

    if (LittleFS.exists(altSenaryoYolu)) {
      Serial.printf("[uprog-tetik] Alt senaryo bulundu: %s. Baslatiliyor...\n", bilesen_ani.c_str());

      if (ualt_dosya) ualt_dosya.close();
      ualt_dosya = LittleFS.open(altSenaryoYolu, "r");
      if (ualt_dosya) {
        altDosyaCalisiyor = true;
        aktifAltDosyaAdi = bilesen_ani;

        // 🎯 SİHİRLİ DOKUNUŞ: Ana dosyanın while döngüsünü anında kır!
        // Böylece kod uprogram.txt okumayı bırakıp hemen alt dosyaya dallanacaktır. /_PR1.txt
        
        return;
      }
    } else {
      dsag = dsaganaliz(dsag);
      txsend(dsag);
      return;
    }
  }
*/






  if (aktifpinno == -100) {
    programerrorlog += "tanimli olmayan değişken var: " + dsol + " Satir:" + String(satirsayisip) + "\n";
  }
}



String dsaganaliz(String dsag) {
  if (dsag.indexOf("@") > -1) {
    String dsagtmp = dsag;
    String newdsag = "";
    int baslangic = 0;
    for (int edicindon = 0; edicindon < 200; edicindon++) {
      int edindex = dsagtmp.indexOf("@");
      newdsag = dsagtmp.substring(baslangic, edindex);
      dsagtmp = dsagtmp.substring(edindex + 1, dsagtmp.length());
      String deis = "";
      if (dsagtmp.indexOf(",") > -1) {
        String deis = dsagtmp.substring(0, dsagtmp.indexOf(","));
        dsagtmp = dsagtmp.substring(dsagtmp.indexOf(","), dsagtmp.length());
        Serial.print("DEĞİŞKEN İSMİ ");
        Serial.println(deis);
        for (int j = 0; j < 31; j++) {
          if (degis[j] == deis) {
            newdsag += degdeg[j];
            break;
          }
        }
      }
      edindex = dsagtmp.indexOf("@");
      if (edindex < 0) {
        newdsag += dsagtmp;
        dsagtmp = "";
        dsag = newdsag;
        newdsag = "";
        deis = "";
        break;
      }
    }
  }
  return dsag;
}






// --- 1. BAĞIMSIZ ZAMAN EKSİLTME MOTORU ---
void timerGeriSay() {
  if (millis() >= milis100) {
    // 1. STANDART PROGRAM TİMER'LARI (100ms'de bir 1 eksiltir)
    for (int ii = 0; ii < MAX_TIMERS; ii++) {
      if (tmris[ii].length() > 0) {
        float standartVal = tmrdeg[ii].toFloat();
        if (standartVal > 0) {
          tmrdeg[ii] = String(standartVal - 1);
        }
      }
    }

    // 2. UZUN METRAJ PROGRAM TİMER'LARI (100ms'de bir 1 eksiltir)
    for (int ii = 0; ii < MAX_TIMERS; ii++) {
      if (utmris[ii].length() > 0) {
        float uzunmetrajVal = utmrdeg[ii].toFloat();
        if (uzunmetrajVal > 0) {
          utmrdeg[ii] = String(uzunmetrajVal - 1);
        }
      }
    }
    milis100 = millis() + 100;
  }
}



String sagsolicimatislem(String sosa) {
  char oprt = 0;

  if (sosa.indexOf("+") > 0) oprt = '+';
  else if (sosa.indexOf("-") > 0) oprt = '-';
  else if (sosa.indexOf("*") > 0) oprt = '*';
  else if (sosa.indexOf("/") > 0) oprt = '/';
  else if (sosa.indexOf("^") > 0) oprt = '^';
  else if (sosa.indexOf("%") > 0) oprt = '%';
  else return sosa;

  String solN = sosa.substring(0, sosa.indexOf(oprt));
  String sagN = sosa.substring(sosa.indexOf(oprt) + 1, sosa.length());

  for (int d = 0; d < 31; d++) {
    if (solN == degis[d]) {
      solN = degdeg[d];
      break;
    }
  }

  for (int d = 0; d < 31; d++) {
    if (sagN == degis[d]) {
      sagN = degdeg[d];
      break;
    }
  }

  float solsayi = atof(solN.c_str());
  float sagsayi = atof(sagN.c_str());

  float sonuc = 0;

  switch (oprt) {
    case '+':
      sonuc = solsayi + sagsayi;
      break;

    case '-':
      sonuc = solsayi - sagsayi;
      break;

    case '*':
      sonuc = solsayi * sagsayi;
      break;

    case '/':
      if (sagsayi != 0)
        sonuc = solsayi / sagsayi;
      else {
        programerrorlog += "Sifira bolme hatasi. Satir:" + String(satirsayisip) + "\n";
        return sosa;
      }
      break;

    case '^':
      sonuc = pow(solsayi, sagsayi);
      break;

    case '%':
      if ((int)sagsayi != 0)
        sonuc = (int)solsayi % (int)sagsayi;
      else {
        programerrorlog += "Mod sifira bolunemez. Satir:" + String(satirsayisip) + "\n";
        return sosa;
      }
      break;
  }  // <-- switch burda bitiyor

  // DOĞRU YER: Başarılı hesaplamaların ardından değer burada döndürülüyor
  return String(sonuc);
}