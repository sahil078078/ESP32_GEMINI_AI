# Serial Monitor se diagnosis

Pehle 115200 baud select karein aur reset dabayein. Last successful state ya HTTP code dekhein.

Mic ke liye [INMP441 wiring](diagrams/microphone.png), silent speaker ke liye [MAX98357A wiring](diagrams/amplifier-speaker.png), aur unexpected reset ke liye [power connections](diagrams/power.png) se shuru karein.

| Symptom | Check ya action |
| --- | --- |
| Boot text missing ya unreadable | USB data cable, selected COM port aur 115200 baud check karein. Monitor kholne ke baad EN dabayein. |
| VS Code mein `platformio-ide.build` missing ya IDE installation failed | Is workspace ko kholkar **Developer: Reload Window** chalaayein. **Ctrl+Shift+B → Build JARVIS firmware** verified CLI task use karta hai. |
| Upload par Connecting ruk gaya | Board port select karein. DevKit par zaroorat pade to Connecting ke dauran BOOT hold karke transfer start hone par chhod dein. |
| Wi-Fi teen attempts ke baad fail | 2.4 GHz SSID, password, signal aur router DHCP check karein. Private header change ke baad reflash karein. Router ready hone par button dabaayein. |
| IP mil gaya, time sync fail | Router Internet, DNS aur outbound UDP 123 check karein. Certificate checks ke liye valid UTC chahiye. |
| HTTPS open fail | DNS, Internet, system time, CA bundle aur before TLS heap/largest block dekhein. Captive portal wala Wi-Fi interactive login maang sakta hai. |
| HTTP 400 | Key valid hai ya nahi dekhein. Configured model ki modalities, voice aur thinking settings verify karein. Default settings se compare karein. |
| HTTP 401 / 403 | AI Studio project, key restrictions, API access aur regional availability check karein. |
| HTTP 404 | Dono model IDs aur v1beta availability official model directory mein verify karein. |
| HTTP 429 | AI Studio rate limits aur per-model free quota dekhein. Reset ke baad fresh press karein. |
| HTTP 500 / 503 | Service temporary problem ho sakti hai. Thodi der baad fresh turn karein. Firmware request apne aap repeat nahi karta. |
| Mic initialization fail ya RMS zero | 3V3, common GND, SCK/WS, SD aur L/R grounded verify karein. Mic mode mein readings compare karein. I2S init success sirf controller configure hona batata hai. |
| Speech distorted | Peak baar-baar 32767/32768 aaye to MICROPHONE_GAIN kam karein. Bahut kam RMS ho to mic port, distance aur gain dekhein. |
| Tone silent | Amp VIN, common GND, DIN, BCLK/LRC aur breakout SD/EN check karein. Dono speaker wires amplifier output par hon. Speaker mode se isolate karein. |
| Playback ke waqt board reset | Regulated supply aur power wiring check karein. Volume kam karke speaker mode dobara try karein. |
| Recording reduced / insufficient RAM | Ready aur before TLS ka largest block dekhein. Chhota sawaal use karein ya MAX_RECORDING_SECONDS kam karein. Full clip ke liye 96,044 contiguous bytes aur alag se TLS headroom chahiye. |
| Empty, blocked ya truncated answer | Ek seedha, short sawaal poochhein. Text mode se model access check karein. |
| Invalid Base64, unsupported format, incomplete WAV/HTTP | Signal aur model default check karein. Is build ko PCM WAV response chahiye. Model badalne se output format badal sakta hai. Partial answer bajne ke baad stream tootne par remaining playback stop hota hai. |
| Playback mein gaps | Short answer aur stable Wi-Fi se try karein. Streaming ke waqt network PCM playback speed se peeche ho sakta hai. |
| Button repeat ya response missing | INPUT_PULLUP ke liye switch GPIO32 se GND tak ho. IDLE aane ke baad release karke naya press karein. |

Live text theek ho aur TTS quota unavailable ho to Audio mode se Serial answer verify karein. [Gemini pricing](https://ai.google.dev/gemini-api/docs/pricing) · [Model directory](https://ai.google.dev/gemini-api/docs/models)
