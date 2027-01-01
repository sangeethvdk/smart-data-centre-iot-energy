#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include "control.h"
const char* BASE="dc-lab-86d71c9cfa12";
const char* BROKER="broker.emqx.io";
const int PIN_MAINS=32, PIN_DG=33, PIN_SOC=34, PIN_DHT=4;
const int PIN_GRID=13, PIN_UPS=14, PIN_GEN=25, PIN_CRIT=26, PIN_AUX=27, PIN_FAN=18, PIN_ALARM=19;
WiFiClient wifi; PubSubClient mqtt(wifi); DHT dht(PIN_DHT,DHT22);
PowerController control;
bool remoteMainsFail=false, remoteDgFault=false, dgEnabled=true, auxRequested=true, forceFan=false;
float tempC=25; bool tempValid=false;
uint32_t lastDht=0,lastPublish=0,lastReconnect=0;
String topic(const char* suffix){return String(BASE)+"/"+suffix;}
void received(char* t, byte* data, unsigned int n){
  if(String(t)!=topic("cmd") || n>40) return;
  String c; for(unsigned int k=0;k<n;k++)c+=(char)data[k];
  if(c=="mains:fail")remoteMainsFail=true;
  else if(c=="mains:restore")remoteMainsFail=false;
  else if(c=="dg:fault")remoteDgFault=true;
  else if(c=="dg:restore")remoteDgFault=false;
  else if(c=="dg:enable")dgEnabled=true;
  else if(c=="dg:disable")dgEnabled=false;
  else if(c=="aux:on")auxRequested=true;
  else if(c=="aux:off")auxRequested=false;
  else if(c=="cooling:on")forceFan=true;
  else if(c=="cooling:auto")forceFan=false;
  else return;
  Serial.println("Command: "+c);
}
void setup(){
  Serial.begin(115200);
  pinMode(PIN_MAINS,INPUT_PULLUP); pinMode(PIN_DG,INPUT_PULLUP);
  for(int p:{PIN_GRID,PIN_UPS,PIN_GEN,PIN_CRIT,PIN_AUX,PIN_FAN,PIN_ALARM}){pinMode(p,OUTPUT); digitalWrite(p,LOW);}
  analogReadResolution(12);
  dht.begin(); WiFi.mode(WIFI_STA); WiFi.begin("Wokwi-GUEST","",6);
  mqtt.setServer(BROKER,1883); mqtt.setCallback(received); mqtt.setBufferSize(768); mqtt.setSocketTimeout(2);
}
void loop(){
  uint32_t now=millis();
  if(now-lastDht>=2000 || lastDht==0){lastDht=now;float t=dht.readTemperature();tempValid=!isnan(t);if(tempValid)tempC=t;}
  bool physicalMains=digitalRead(PIN_MAINS)==HIGH;
  bool physicalDg=digitalRead(PIN_DG)==HIGH;
  int soc=constrain(map(analogRead(PIN_SOC),0,4095,0,100),0,100);
  Inputs i{physicalMains&&!remoteMainsFail,physicalDg&&!remoteDgFault,dgEnabled,auxRequested,forceFan,soc,tempC,tempValid};
  State s=control.update(now,i);
  // Logic-only indicators; never connect these pins to actual transfer equipment.
  // De-energize previous source before lighting new source indicator.
  static Source prior=OFF;
  if(prior!=s.source){
    digitalWrite(PIN_GRID,LOW);digitalWrite(PIN_UPS,LOW);digitalWrite(PIN_GEN,LOW);
    if(s.source==GRID)digitalWrite(PIN_GRID,HIGH);
    if(s.source==UPS)digitalWrite(PIN_UPS,HIGH);
    if(s.source==DG)digitalWrite(PIN_GEN,HIGH);
    prior=s.source;
  }
  digitalWrite(PIN_CRIT,s.critical);digitalWrite(PIN_AUX,s.aux);digitalWrite(PIN_FAN,s.cooling);
  digitalWrite(PIN_ALARM,s.alarm);
  if(WiFi.status()==WL_CONNECTED){
    if(!mqtt.connected() && now-lastReconnect>5000){
      lastReconnect=now;
      String id="dc-esp-"+String((uint32_t)ESP.getEfuseMac(),HEX);
      if(mqtt.connect(id.c_str(),topic("availability").c_str(),0,true,"offline")){
        mqtt.publish(topic("availability").c_str(),"online",true);
        mqtt.subscribe(topic("cmd").c_str());
        Serial.println("MQTT connected");
      }
    }
    if(mqtt.connected())mqtt.loop();
    if(mqtt.connected() && now-lastPublish>=1000){
      lastPublish=now;
      unsigned minutes=s.loadW&&soc>15 ? (unsigned)(48.0*100*(soc-15)/100.0*.85/s.loadW*60.0):0;
      char buf[600];
      snprintf(buf,sizeof(buf),"{\"source\":\"%s\",\"mains\":%d,\"dgAvailable\":%d,\"dgEnabled\":%d,\"dgStarting\":%d,\"dgReady\":%d,\"soc\":%d,\"temp\":%.1f,\"tempValid\":%d,\"critical\":%d,\"aux\":%d,\"cooling\":%d,\"alarm\":%d,\"loadW\":%u,\"backupMin\":%u,\"remoteMainsFail\":%d,\"remoteDgFault\":%d,\"auxRequested\":%d,\"forceFan\":%d}",sourceName(s.source),i.mains,i.dgAvailable,dgEnabled,s.starting,s.dgReady,soc,tempC,tempValid,s.critical,s.aux,s.cooling,s.alarm,s.loadW,minutes,remoteMainsFail,remoteDgFault,auxRequested,forceFan);
      mqtt.publish(topic("state").c_str(),buf,false);
      Serial.println(buf);
    }
  }
  delay(20);
}
