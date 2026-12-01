





void dosyaYazusers() {
  dosya.close();
  LittleFS.remove("/usrnamepass.txt");
  dosya = LittleFS.open("/usrnamepass.txt", "w+");
  if (dosya) {
    dosya.println(users);
    dosya.close();
    Serial.println("Write bitti");
  }
  dosya.close();
}

void dosyaOkuusers() {

  dosya = LittleFS.open("/usrnamepass.txt", "r");
  if (dosya) {
    // dosya başarı ile açıldı;

    users = dosya.readString();
    String hamMetin = users;
    int userCount = 0;

    // Satır satır bölmek için döngü (Her satır bir kullanıcı)
    while (hamMetin.length() > 0 && userCount < MAX_USER) {
      int satirSonu = hamMetin.indexOf("\n");
      String satir = (satirSonu == -1) ? hamMetin : hamMetin.substring(0, satirSonu);
      satir.trim();  // Varsa boşlukları temizle

      if (satir.length() > 0) {
        // Satır içindeki virgüllerin yerini bul (Örn: ali,1234,2)
        int ilkVirgul = satir.indexOf(",");
        int ikinciVirgul = satir.lastIndexOf(",");

        if (ilkVirgul != -1 && ikinciVirgul != -1 && ilkVirgul != ikinciVirgul) {
          usernames[userCount] = satir.substring(0, ilkVirgul);
          passwords[userCount] = satir.substring(ilkVirgul + 1, ikinciVirgul);
          userLevels[userCount] = satir.substring(ikinciVirgul + 1).toInt();  // 1 veya 2 yapar

          userCount++;
        }
      }

      // İşlenen satırı metinden at, kalana bak
      if (satirSonu == -1) break;
      hamMetin = hamMetin.substring(satirSonu + 1);
    }

    dosya.close();
    //Serial.println("read bitti");
  } else {
    dosya.close();
    users = "admin,1111,2\n";
    dosyaYazusers();
  }
}


void dosyaokussidpass() {


  //if (digitalRead(FactoryDefault) == HIGH) {
    // cleareprom();
  //}


  dosya = LittleFS.open("/ssidpass.txt", "r");
  if (dosya) {
    // dosya başarı ile açıldı;
    String ssidoc = dosya.readStringUntil('\n');
    ssid = ssidoc.substring(0, ssidoc.length() - 1);
    //Serial.println(ssid);

    String passoc = dosya.readStringUntil('\n');
    pass = passoc.substring(0, passoc.length() - 1);
    //Serial.println(pass);

    dosya.close();
    //Serial.println("read bitti");
  }
}

String myssidyazilimi = "";
void dosyayazmyssidname() {
                  reConnectsayac=0;
  dosya.close();
  LittleFS.remove("/myssidname.txt");
  dosya = LittleFS.open("/myssidname.txt", "w+");
  dosya.println(myssidyazilimi);
Serial.println(myssidyazilimi);
  dosya.close();
  dosyaokumyssidname();
  WiFi.hostname(esphostname);
  WiFi.softAP(esphostname, "12345678");
//  fbchzkaydial();

}



void dosyaokumyssidname() {
  //   я
  int yazili = 0;
  myssidyazilimi = "";
  dosya.close();
  dosya = LittleFS.open("/myssidname.txt", "r");

  if (dosya) {
    String gecicimyssidname = dosya.readStringUntil('\n');
    gecicimyssidname = gecicimyssidname.substring(0, gecicimyssidname.length() - 1);
    Serial.println(gecicimyssidname);
    myssidyazilimi = gecicimyssidname;
    yazili = gecicimyssidname.length();
    dosya.close();
    if (yazili < 1) { myssidyazilimi = "v3"; }
         esphostname = "" + myssidyazilimi;
  }
}





void dosyaokupindurum()
{
                pindurumrecyap=false;
                dosya.close();
                dosya = LittleFS.open("/pindurum.txt", "r");
                if (dosya) {
                String en = dosya.readStringUntil('\n');
                pindurumrec = en.substring(0,en.length()-1);
                }
                dosya.close();
                Serial.print("pindurumrec "); Serial.println(pindurumrec);

if(fben==0){
                String pindurumrectmp = pindurumrec;                
                for (int y=0;y<pinsayisi;y++)
                {
                  if(pindurumrectmp.length()<2) break;
                  String pn=pindurumrectmp.substring(0,pindurumrectmp.indexOf(":"));
                  String ps=pindurumrectmp.substring(pindurumrectmp.indexOf(":")+1,pindurumrectmp.indexOf(","));
                  pindurumrectmp=pindurumrectmp.substring(pindurumrectmp.indexOf(",")+1,pindurumrectmp.length());
                  //Serial.println(pn);
                  //Serial.println("pindurumrectmp : " + pindurumrectmp);
                  for (int x=0;x<pinsayisi;x++)
                  {
                    if(pn==pinname[x]){
                      PinState[x]=ps;ePinState[x]=ps;
                    //  Serial.print("pinname ");Serial.print(pn);Serial.print(" pinstate ");Serial.println(ps);
                    break;
                    }
                  }
                }
            }
}




void dosyayazpindurum()
{

                String pindurumrec="";
                pindurumrecyap=false;                
                for (int x=0;x<pinsayisi;x++)
                {
                  if(pinmode[x]=="OUT")
                  {
                    pindurumrec+= pinname[x]+":"+PinState[x]+",";
                  }
                }
              
                dosya.close();
                LittleFS.remove("/pindurum.txt");
                dosya = LittleFS.open("/pindurum.txt", "w+");
                if (dosya) {
                  dosya.println(pindurumrec);
                }
                dosya.close();
                

if(fben==0){
                String pindurumrectmp = pindurumrec;                
                for (int y=0;y<pinsayisi;y++)
                {
                  if(pindurumrectmp.length()<2) break;
                  String pn=pindurumrectmp.substring(0,pindurumrectmp.indexOf(":"));
                  String ps=pindurumrectmp.substring(pindurumrectmp.indexOf(":")+1,pindurumrectmp.indexOf(","));
                  pindurumrectmp=pindurumrectmp.substring(pindurumrectmp.indexOf(",")+1,pindurumrectmp.length());
                  //Serial.println(pn);
                  //Serial.println("pindurumrectmp : " + pindurumrectmp);
                  for (int x=0;x<pinsayisi;x++)
                  {
                    if(pn==pinname[x]){
                      PinState[x]=ps;ePinState[x]=ps;
                    //  Serial.print("pinname ");Serial.print(pn);Serial.print(" pinstate ");Serial.println(ps);
                    break;
                    }
                  }
                }
            }



}

void menutextcoloku() {
  dosya.close();
  dosya = LittleFS.open("/menutextcol.txt", "r");
  if (dosya) {
    String menutextcol1 = dosya.readStringUntil('\n');
    menutextcol = menutextcol1.substring(0, menutextcol1.length() - 1);
    dosya.close();
  } else {
    menutextcol = "000000";
  }
}

void menutextcolyaz() {
  dosya.close();
  LittleFS.remove("/menutextcol.txt");
  //Serial.println(butonpbgcol);
  dosya = LittleFS.open("/menutextcol.txt", "w+");
  dosya.println(menutextcol);
  dosya.close();
  menutextcoloku();
}


void dosyaYazAutDurum(){
              dosya.close();
            LittleFS.remove("/autdurum.txt");
            dosya = LittleFS.open("/autdurum.txt", "w+");
            if (dosya) {
              dosya.print("2");
              dosya.flush();
              dosya.close();
            }
}


void dosyaOkuAutDurum() {
  // Varsayılan olarak aut = 0 başlasın
  aut = 0;

  if (LittleFS.exists("/autdurum.txt")) {
    File f = LittleFS.open("/autdurum.txt", "r");
    if (f) {
      String dosyaIcerik = f.readStringUntil('\n');
      dosyaIcerik.trim();
      f.close();

      if (dosyaIcerik == "2") {
        aut = 2;
        Serial.println(F("[AUT] Kalici Login Aktif: aut=2 olarak baslatildi."));
      }
    }
  }
}






