![ElectroBuild ThermoSmart](images/github_banner.jpg)

# ElectroBuild ThermoSmart
টেরারিয়ামের জন্য ESP8266 Wi-Fi হিটার কন্ট্রোলার।

## ফিচার
- পছন্দমতো ON/OFF তাপমাত্রা
- লাইভ তাপমাত্রা ও আর্দ্রতা
- Wi-Fi স্ক্যান ও ওয়েব ড্যাশবোর্ড
- কারেন্ট গেলেও সেটিং থাকে
- সেন্সর নষ্ট হলে হিটার বন্ধ

## সহজ ইনস্টল (কোড ছাড়া)
বোর্ড: NodeMCU ESP8266 (ESP-12E)
```
pip install esptool
esptool --chip esp8266 --port COM5 write_flash 0x0 firmware/ThermoSmart_v1.0.bin
```
`COM5`-এর জায়গায় নিজের পোর্ট দিন।
- ওয়্যারিং: DHT11 → D2, রিলে (Active LOW) → D1
- Wi-Fi: `ElectroBuild ThermoSmart`
- পাসওয়ার্ড: `Electrobuild2027`
- পেজ: http://192.168.4.1

## ছবি
| ভেতরের অংশ | পার্টস |
|---|---|
| ![inside](images/2_inside.jpg) | ![parts](images/4_parts.jpg) |


## ফাইল
- `ThermoSmart/ThermoSmart.ino` : মূল কোড (AP, সেন্সর, রিলে, সেটিং সেভ)
- `ThermoSmart/page.h` : ওয়েব পেজ
- `ThermoSmart/logo.h` : আপনার লোগো (ফ্ল্যাশে রাখা)

## আপলোড
1. Arduino IDE-তে ESP8266 board package ইনস্টল করুন, বোর্ড: NodeMCU 1.0 (ESP-12E).
2. Library Manager থেকে "DHT sensor library" (Adafruit) ইনস্টল করুন, dependency সহ।
3. `ThermoSmart.ino` খুলে Upload দিন।

## ওয়্যারিং
| অংশ | NodeMCU |
|---|---|
| DHT11 VCC / DATA / GND | 3V3 / D2 / GND |
| রিলে VCC / IN / GND | VIN (USB 5V) / D1 / GND |

DHT11 মডিউল না হয়ে খালি সেন্সর হলে DATA ও 3V3-এর মাঝে 10k রেজিস্টর দিন।

## ব্যবহার
Wi-Fi: **ElectroBuild ThermoSmart**, পাসওয়ার্ড: **Electrobuild2027**। তারপর ব্রাউজারে `http://192.168.4.1`।

প্রথমবার সিস্টেম OFF, ON = 20, OFF = 25। টগল ও তাপমাত্রা কারেন্ট গেলেও থাকে।
কারেন্ট আসার সময় তাপমাত্রা দুই সীমার মাঝে থাকলে, 20 বা নিচে না নামা পর্যন্ত হিটার বন্ধ থাকে।

## হোম Wi-Fi
ডিভাইসের হটস্পটে যুক্ত হয়ে `192.168.4.1` খুলুন, নিচে "Home Wi-Fi"-তে নাম ও পাসওয়ার্ড দিন (শুধু 2.4 GHz)। কিছুক্ষণ পর পেজে IP দেখাবে। একই Wi-Fi-এর যেকোনো ডিভাইস সেই IP (বা অনেক ডিভাইসে `http://thermosmart.local`) খুলতে পারবে। যুক্ত হওয়ার 1 মিনিট পর হটস্পট বন্ধ হয়। হোম Wi-Fi না পেলে আবার চালু হয়। Wi-Fi বদলাতে রাউটার বন্ধ করে হটস্পটে যুক্ত হন।
লক্ষ্য করুন: হোম Wi-Fi-এর যে কেউ হিটার নিয়ন্ত্রণ করতে পারবে।

## রিলে টেস্ট (হিটার লাগানোর আগে)
সিস্টেম OFF থাকলে রিলে বন্ধ থাকবে। কোডটি Active LOW রিলের জন্য। স্থায়ী ব্যবহারে ট্রানজিস্টর ড্রাইভার বা 3.3V-compatible রিলে বেশি নিরাপদ।

## নিরাপত্তা
- হিটার 220V: ঢাকা বক্স, ফিউজ, মোটা তার ব্যবহার করুন; লাইভ তার রিলের COM-NO দিয়ে নিন।
- 10A লেখা ছোট রিলে দিয়ে বড় হিটার (1000W+) সরাসরি চালাবেন না; contactor ব্যবহার করুন।
- হিটারে আলাদা থার্মাল কাট-অফ রাখুন। শুধু সফটওয়্যারের ওপর ভরসা করবেন না।

## অন্যান্য ফাইল
- `images/` : README-র ছবি
- `LICENSE` : MIT লাইসেন্স
- `firmware/ThermoSmart_v1.0.bin` : রেডিমেড ফার্মওয়্যার
