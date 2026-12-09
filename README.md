# Chritmas Countdown Clock

## Version 1
This is a continuation of the [dot matrix clock](https://github.com/delingren/dot-matrix-clock) project. All the hardware related material is covered in that project, in addition to WiFi connection and time synchronization.

A video is worth 1000 words.

![demo](./demo.mov)

It starts with a countdown to Xmas 2025 (the timestamp is hardcoded for simplicity). Once Xmas is reached, it displays an image, a "Merry Christmas" message, and sprinkles some snowflakes once a second. For testing, I just used a fake timestamp 5 seconds from the moment the time is synced.

I wrote two separate sketches to test both parts and put them together in [integration](./integration/) folder. Note that you need to add your own `wifi_info.h` that would look like this:

```
const char *ssid = "MY_WIFI_SSID";
const char *password = "PASSWORD";
```

There are many ways to provision WiFi on a ESP32. But I chose to hard code for simplicity.

For the tree image, I composed a 32x32 image in GIMP, and converted it to C code using this [neat little tool](https://marlinfw.org/tools/rgb565/converter.html). I don't have a single artistic bone in me. If you come up with a better graphic, please share with me!

These dot matrix displays can be daisy chained. So after finishing the first version, I got 4 displays and tiled them into a bigger one! Check out the code in [2x2](./2x2/) folder. With the extra real estate, I am able to display more graphics!

![2x2](./IMG_1891.jpeg)

## Version 2
* I decided to have some fun and make a tiny one with a 0.96 inch 160x80 TFT display. 
* I also used an ESP32C5 Zero to support 5GHz WiFi.
* Instead of hard coding WiFi info, I decide to try WiFiManager library for provisioning WiFi.

### Provisioning
When booting for the first time, or the stored WiFi cannot be connected, it'd start a WiFi access point with the SSID "MERRY-XMAS". Select the WiFi from the phone, and a captive page should pop up.

![captive1](./IMG_0914.png)

If the captive page does not show up, open the browser and go to 192.168.4.1. Either way, click on "Configure WiFi" and choose a WiFi access point. It'll automatically reboot after a few seconds.

![captive2](./IMG_0915.png)

Then I 3d printed an enclosure. Here's the result:

![results](./IMG_0918.jpeg)