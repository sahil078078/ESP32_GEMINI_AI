#include <Arduino.h>
#include "app_state.h"
#include "audio_input.h"
#include "audio_output.h"
#include "config.h"
#include "credentials.h"
#include "gemini_client.h"
#include "wifi_manager.h"

SET_LOOP_TASK_STACK_SIZE(14 * 1024);

namespace
{
  constexpr bool online = RUN_MODE == Mode::Assistant || RUN_MODE == Mode::Wifi ||
                          RUN_MODE == Mode::Text || RUN_MODE == Mode::Audio || RUN_MODE == Mode::Tts;
  constexpr bool needMic = RUN_MODE == Mode::Assistant || RUN_MODE == Mode::Mic ||
                           RUN_MODE == Mode::Audio || RUN_MODE == Mode::Mock;
  constexpr bool needSpeaker = RUN_MODE == Mode::Assistant || RUN_MODE == Mode::Speaker ||
                               RUN_MODE == Mode::Tts || RUN_MODE == Mode::Mock;
  Recording clip;
  Speaker speaker;
  Reply reply;
  bool hardwareReady = false, manualRetry = false;
  uint32_t errorAt, recordAt;

  class Button
  {
  public:
    void reset()
    {
      raw = stable = (digitalRead(BUTTON_PIN) == LOW);
      changed = millis();
      armed = !stable;
    }
    bool update()
    {
      bool reading = digitalRead(BUTTON_PIN) == LOW;
      if (reading != raw)
      {
        raw = reading;
        changed = millis();
      }
      if (raw == stable || millis() - changed < DEBOUNCE_MS)
        return false;
      stable = raw;
      if (!stable)
      {
        armed = true;
        return false;
      }
      bool event = armed;
      armed = false;
      return event;
    }
    bool down() const { return stable; }

  private:
    bool raw = false, stable = false, armed = false;
    uint32_t changed = 0;
  } button;

  void idle()
  {
    button.reset();
    setState(State::IDLE);
  }
  void error(const char *message, bool waitForButton = false)
  {
    Mic::stop();
    speaker.stop(false);
    clip.release();
    Serial.println(message);
    logMemory("error");
    setState(State::ERROR);
    manualRetry = waitForButton;
    if (manualRetry)
      Serial.println("Correct the problem, then press the button to retry setup.");
    button.reset();
    errorAt = millis();
  }
  void prepare()
  {
    if (online && !WifiManager::ready() && !WifiManager::connectAndSync())
    {
      error("Network setup failed.", true);
      return;
    }
    if (!hardwareReady)
    {
      if (needMic && !Mic::begin())
      {
        error("Microphone I2S initialization failed.", true);
        return;
      }
      if (needMic)
        Serial.println("Microphone RX initialized on I2S0.");
      if (needSpeaker && !speaker.begin())
      {
        error("Speaker I2S initialization failed.", true);
        return;
      }
      if (needSpeaker)
        Serial.println("Speaker TX initialized on I2S1.");
      hardwareReady = true;
    }
    if (RUN_MODE == Mode::Mic && !Mic::start())
    {
      error("Microphone start failed.", true);
      return;
    }
    logMemory("ready");
    idle();
  }
  void startTurn()
  {
    if (RUN_MODE == Mode::Speaker)
    {
      if (!speaker.tone())
        error("Test tone failed.");
      else
        idle();
    }
    else if (RUN_MODE == Mode::Text)
      setState(State::GEMINI_PROCESSING);
    else if (RUN_MODE == Mode::Tts)
    {
      strcpy(reply.text, "Hello! Your JARVIS speaker is ready.");
      setState(State::TTS_PROCESSING);
    }
    else if (needMic)
    {
      if (!clip.allocate() || !Mic::start())
      {
        error("Unable to start recording.");
        return;
      }
      recordAt = millis();
      setState(State::RECORDING);
    }
  }
  void record()
  {
    // End on either the debounced release, sample cap, or wall clock cap.
    if (!button.down() || clip.frames >= clip.capacity ||
        millis() - recordAt >= 1000 * clip.capacity / MICROPHONE_SAMPLE_RATE)
    {
      Mic::stop();
      if (clip.frames < MICROPHONE_SAMPLE_RATE / 10)
      {
        error("Clip too short. Hold while speaking.");
        return;
      }
      wavHeader(clip.wav, MICROPHONE_SAMPLE_RATE, clip.frames * 2);
      Serial.printf("Recorded %u ms, %u WAV bytes.\n", unsigned(clip.frames * 1000 / MICROPHONE_SAMPLE_RATE),
                    unsigned(clip.bytes()));
      setState(State::GEMINI_PROCESSING);
      return;
    }
    size_t frames;
    int16_t *dest = reinterpret_cast<int16_t *>(clip.wav + 44) + clip.frames;
    if (!Mic::read(dest, clip.capacity - clip.frames, frames))
    {
      error("Microphone read failed.");
      return;
    }
    clip.frames += frames;
  }
  void micMeter()
  {
    static uint64_t squares = 0;
    static unsigned count = 0, peak = 0;
    int16_t data[128];
    size_t n;
    if (!Mic::read(data, 128, n))
    {
      error("Microphone read failed.", true);
      return;
    }
    for (size_t i = 0; i < n; ++i)
    {
      int32_t v = data[i];
      squares += uint32_t(v * v);
      peak = std::max(peak, unsigned(abs(v)));
    }
    count += n;
    if (count >= MICROPHONE_SAMPLE_RATE / 2)
    {
      Serial.printf("RMS %.0f, peak %u / 32768\n", sqrt(double(squares) / count), peak);
      squares = 0;
      count = peak = 0;
    }
  }
  void process()
  {
    bool ok;
    if (RUN_MODE == Mode::Mock)
    {
      clip.release();
      ok = mockAnswer(reply);
    }
    else
      ok = askGemini(RUN_MODE == Mode::Text ? nullptr : &clip, reply);
    if (!ok)
    {
      error("Gemini answer failed.");
      return;
    }
    if ((geminiKey[0] && strstr(reply.text, geminiKey)) ||
        (wifiPassword[0] && strstr(reply.text, wifiPassword)))
      Serial.println("Answer contains a private credential.");
    else
      Serial.printf("%s: %s\n", ASSISTANT_NAME, reply.text);
    if (needSpeaker)
      setState(State::TTS_PROCESSING);
    else
      idle();
  }
}
void setup()
{
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  if (LED_PIN >= 0)
    pinMode(LED_PIN, OUTPUT);
  button.reset();
  Serial.printf("\n%s boot, mode %d\n", ASSISTANT_NAME, int(RUN_MODE));
  setState(State::BOOTING);
  logMemory("boot");
}
void loop()
{
  bool pressed = button.update();
  switch (currentState())
  {
  case State::BOOTING:
    if (online)
      setState(State::WIFI_CONNECTING);
    else
      prepare();
    break;
  case State::WIFI_CONNECTING:
  case State::RECONNECTING:
    prepare();
    break;
  case State::IDLE:
    if (online && !WifiManager::ready())
      setState(State::RECONNECTING);
    else if (RUN_MODE == Mode::Mic)
      micMeter();
    else if (RUN_MODE == Mode::Button)
    {
      static bool previous = false;
      if (previous != button.down())
        Serial.println(button.down() ? "Pressed" : "Released");
      previous = button.down();
    }
    else if (pressed)
      startTurn();
    break;
  case State::RECORDING:
    record();
    break;
  case State::GEMINI_PROCESSING:
    process();
    break;
  case State::TTS_PROCESSING:
  {
    // RX is disabled from the end of capture until the next button press.
    bool ok = RUN_MODE == Mode::Mock ? mockSpeech(speaker) : speakGemini(reply.text, speaker);
    speaker.stop(ok);
    if (ok)
      idle();
    else
      error("TTS/playback failed.");
    break;
  }
  case State::PLAYING:
    break; // The streaming PCM callback owns this state until it drains.
  case State::ERROR:
    if (manualRetry && pressed)
      setState(online ? State::RECONNECTING : State::BOOTING);
    else if (!manualRetry && millis() - errorAt >= 1200)
      idle();
    break;
  }
  delay(1);
}
