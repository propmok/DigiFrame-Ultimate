/* DigiFrame — Home Assistant MQTT discovery, command subscriber & state publisher */
#pragma once

static uint8_t mqttSavedBright = 100;

String mqttJsonEsc(String s) {
  s.replace("\\", "\\\\");
  s.replace("\"", "\\\"");
  return s;
}

String mqttTopic(const char *sub) {
  return "digiframe/" + deviceId() + "/" + String(sub);
}

String mqttClientId() {
  return "digiframe-" + deviceId();
}

void mqttPublishDiscovery(const char *component, const char *objectId, const char *jsonPayload) {
  String topic = "homeassistant/" + String(component) + "/" + mqttClientId() + "/" + String(objectId) + "/config";
  mqtt.publish(topic.c_str(), jsonPayload, true);
}

void mqttSendAllDiscovery() {
  String id = mqttClientId();
  String base = "digiframe/" + deviceId();
  String name = cfgDeviceName.length() ? cfgDeviceName : ("DigiFrame " + deviceId());
  String dev = ",\"device\":{\"ids\":[\"" + id + "\"],\"name\":\"" + mqttJsonEsc(name) + "\",\"mf\":\"DigiFrame\",\"mdl\":\"HUB75 64x64\",\"sw\":\"" + String(FW_VERSION) + "\"}";

  String lightCfg = "{\"name\":\"Display\",\"uniq_id\":\"" + id + "_light\",\"avty_t\":\"" + base + "/status\","
                    "\"stat_t\":\"" + base + "/state/power\",\"cmd_t\":\"" + base + "/cmd/power\","
                    "\"bri_stat_t\":\"" + base + "/state/brightness\",\"bri_cmd_t\":\"" + base + "/cmd/brightness\","
                    "\"bri_scl\":255,\"pl_on\":\"ON\",\"pl_off\":\"OFF\"" + dev + "}";
  mqttPublishDiscovery("light", "display", lightCfg.c_str());

  String selCfg = "{\"name\":\"Mode\",\"uniq_id\":\"" + id + "_mode\",\"avty_t\":\"" + base + "/status\","
                  "\"stat_t\":\"" + base + "/state/mode\",\"cmd_t\":\"" + base + "/cmd/mode\","
                  "\"options\":[\"Clock\",\"Ambient\",\"Arcade\",\"Celebrate\"]" + dev + "}";
  mqttPublishDiscovery("select", "mode", selCfg.c_str());

  String txtCfg = "{\"name\":\"Message\",\"uniq_id\":\"" + id + "_msg\",\"avty_t\":\"" + base + "/status\","
                  "\"cmd_t\":\"" + base + "/cmd/msg\",\"ic\":\"mdi:message-text\"" + dev + "}";
  mqttPublishDiscovery("text", "message", txtCfg.c_str());

  String btnCel = "{\"name\":\"Celebrate\",\"uniq_id\":\"" + id + "_cel\",\"avty_t\":\"" + base + "/status\","
                  "\"cmd_t\":\"" + base + "/cmd/celebrate\",\"ic\":\"mdi:party-popper\"" + dev + "}";
  mqttPublishDiscovery("button", "celebrate", btnCel.c_str());

  String btnStop = "{\"name\":\"Back to Clock\",\"uniq_id\":\"" + id + "_stop\",\"avty_t\":\"" + base + "/status\","
                   "\"cmd_t\":\"" + base + "/cmd/stop\",\"ic\":\"mdi:clock-outline\"" + dev + "}";
  mqttPublishDiscovery("button", "stop", btnStop.c_str());

  String senTemp = "{\"name\":\"Weather Temp\",\"uniq_id\":\"" + id + "_temp\",\"avty_t\":\"" + base + "/status\","
                   "\"stat_t\":\"" + base + "/state/temp\",\"unit_of_meas\":\"°C\",\"dev_cla\":\"temperature\"" + dev + "}";
  mqttPublishDiscovery("sensor", "temp", senTemp.c_str());

  String senAqi = "{\"name\":\"Air Quality (US AQI)\",\"uniq_id\":\"" + id + "_aqi\",\"avty_t\":\"" + base + "/status\","
                  "\"stat_t\":\"" + base + "/state/aqi\",\"dev_cla\":\"aqi\"" + dev + "}";
  mqttPublishDiscovery("sensor", "aqi", senAqi.c_str());

  String senPm = "{\"name\":\"PM2.5\",\"uniq_id\":\"" + id + "_pm25\",\"avty_t\":\"" + base + "/status\","
                 "\"stat_t\":\"" + base + "/state/pm25\",\"unit_of_meas\":\"µg/m³\",\"dev_cla\":\"pm25\"" + dev + "}";
  mqttPublishDiscovery("sensor", "pm25", senPm.c_str());

  String senKp = "{\"name\":\"Geomagnetic Kp\",\"uniq_id\":\"" + id + "_kp\",\"avty_t\":\"" + base + "/status\","
                 "\"stat_t\":\"" + base + "/state/kp\",\"ic\":\"mdi:aurora\"" + dev + "}";
  mqttPublishDiscovery("sensor", "kp", senKp.c_str());
}

void mqttCallback(char *topic, byte *payload, unsigned int length) {
  String t = String(topic);
  String msg;
  msg.reserve(length + 1);
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();

  String base = "digiframe/" + deviceId() + "/cmd/";
  if (!t.startsWith(base)) return;
  String cmd = t.substring(base.length());

  if (cmd == "power") {
    if (msg.equalsIgnoreCase("OFF")) {
      if (userBrightness > 0) mqttSavedBright = userBrightness;
      ctlSetBrightness(0);
    } else if (msg.equalsIgnoreCase("ON")) {
      ctlSetBrightness(mqttSavedBright > 0 ? mqttSavedBright : 100);
    }
  } else if (cmd == "brightness") {
    int v = msg.toInt();
    if (v > 0) mqttSavedBright = v;
    ctlSetBrightness(v);
  } else if (cmd == "mode") {
    if (msg.equalsIgnoreCase("Clock")) ctlStop();
    else if (msg.equalsIgnoreCase("Ambient")) startAmbient(-1, true);
    else if (msg.equalsIgnoreCase("Arcade")) startArcade(-1);
    else if (msg.equalsIgnoreCase("Celebrate")) ctlCelebrate();
  } else if (cmd == "msg") {
    if (msg.length()) ctlSendMsg(msg, false);
  } else if (cmd == "celebrate") {
    ctlCelebrate();
  } else if (cmd == "stop") {
    ctlStop();
  }
}
const char *mqttModeName() {
  switch (mode) {
    case MODE_AMBIENT:   return "Ambient";
    case MODE_ARCADE:    return "Arcade";
    case MODE_CELEBRATE: return "Celebrate";
    default:             return "Clock";
  }
}

void mqttPublishState(bool force = false) {
  if (!mqtt.connected()) return;
  static uint32_t lastPub = 0;
  if (!force && millis() - lastPub < 15000) return;
  lastPub = millis();

  mqtt.publish(mqttTopic("status").c_str(), "online", true);
  mqtt.publish(mqttTopic("state/power").c_str(), userBrightness > 0 ? "ON" : "OFF", true);
  mqtt.publish(mqttTopic("state/brightness").c_str(), String(userBrightness).c_str(), true);
  mqtt.publish(mqttTopic("state/mode").c_str(), mqttModeName(), true);

  if (wTemp > -900) {
    mqtt.publish(mqttTopic("state/temp").c_str(), String(wTemp, 1).c_str(), true);
  }
  if (wAqi >= 0) {
    mqtt.publish(mqttTopic("state/aqi").c_str(), String(wAqi).c_str(), true);
  }
  if (wPm25 >= 0) {
    mqtt.publish(mqttTopic("state/pm25").c_str(), String(wPm25, 1).c_str(), true);
  }
  if (auroraKp >= 0) {
    mqtt.publish(mqttTopic("state/kp").c_str(), String(auroraKp, 1).c_str(), true);
  }
}

void mqttInit() {
  mqtt.setBufferSize(1024);
  mqtt.setCallback(mqttCallback);
}

void mqttLoop() {
  if (!mqttEnable || !mqttHost.length() || WiFi.status() != WL_CONNECTED) {

    if (mqtt.connected()) mqtt.disconnect();
    return;
  }

  if (!mqtt.connected()) {
    static uint32_t lastTry = 0;
    if (millis() - lastTry < 10000) return;
    lastTry = millis();

    mqtt.setServer(mqttHost.c_str(), mqttPort > 0 ? mqttPort : 1883);
    String cid = mqttClientId();
    String willTopic = mqttTopic("status");
    bool ok = mqttUser.length()
      ? mqtt.connect(cid.c_str(), mqttUser.c_str(), mqttPass.c_str(), willTopic.c_str(), 0, true, "offline")
      : mqtt.connect(cid.c_str(), willTopic.c_str(), 0, true, "offline");

    if (ok) {
      logLine("MQTT connected to " + mqttHost);
      String subTopic = "digiframe/" + deviceId() + "/cmd/#";
      mqtt.subscribe(subTopic.c_str());
      mqttSendAllDiscovery();
      mqttPublishState(true);
    }
    return;
  }

  mqtt.loop();
  mqttPublishState(false);
}
