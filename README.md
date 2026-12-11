## Dog detection program

A Raspberry Pi with a camera that spots my Doberman, streams live video to my phone, sends me a photo on Telegram and plays an alert through a speaker when he goes where he shouldn't.

## Why I built this

My dog keeps going up the stairs, even though he's not allowed to, and he especially likes to try it at night when nobody is watching. I wanted something that could keep an eye on the stairs and react on its own, so I built it on a Raspberry Pi 3B, so I can leave it running during the night.

## Demo

**Turn on sound to hear the alert!**

https://github.com/user-attachments/assets/07d82c86-5c69-4216-ab7d-18ea354e9d52

As you can see in the demo video, the Pi detected my dog and played a warning sound, which made him return downstairs.


<p align="center">
  <img src="demo/telegram_ss.png" alt="Telegram detection screenshot" width="200">
  <img src="demo/setup.jpg" alt="The setup" width="520">
</p>

## Features

- Dog detection with OpenCV's DNN module and the MobileNet-SSD model
- Live video stream viewable in a browser on localhost
- Telegram alerts with a screenshot of the dog
- Voice warning played through a Bluetooth speaker
- Alert cooldown, so it alerts at most once every 30 seconds
- Runs on a Raspberry Pi 3B using a USB webcam

## Hardware

- Raspberry Pi 3B 
- USB webcam
- Bluetooth speaker (I used a JBL Flip 3), although bluetooth speakers are not ideal since they will turn off after a period of inactivity

## How it works

1. The webcam captures frames at 320×240 to keep things fast on the Raspberry Pi.
2. Every 10th frame is passed through MobileNet-SSD which can detect dogs
3. Detected dogs have a green box drawn around them.
4. When a dog is detected, the Raspberry Pi saves a sreenshot, sends it to Telegram and plays a warning sound.
5. Every frame is encoded as JPEG and streamed to the browser over a simple HTTP server written with raw sockets.

## Setup

### 1. Install dependencies (on the Pi)

```bash
sudo apt update
sudo apt install g++ libopencv-dev v4l-utils curl
```

### 2. Download the model

Download the MobileNet-SSD model files into the project folder:

```bash
wget https://raw.githubusercontent.com/chuanqi305/MobileNet-SSD/master/deploy.prototxt
wget https://raw.githubusercontent.com/chuanqi305/MobileNet-SSD/master/mobilenet_iter_73000.caffemodel
```

Both files come from the [MobileNet-SSD](https://github.com/chuanqi305/MobileNet-SSD) project.


### 3. Configure Telegram (optional)

Create a bot with [@BotFather](https://t.me/BotFather), get your chat ID, then set:

```bash
export TELEGRAM_TOKEN="your-bot-token"
export TELEGRAM_CHAT_ID="your-chat-id"
```


### 4. Add a warning sound

Put a `warning.wav` file in the project folder.


### 5. Build and run

```bash
g++ dog_detection.cpp -o stream $(pkg-config --cflags --libs opencv4)
./stream
```

Then open `http://<your-pi-ip>:8080` in a browser.

## Limitations

- Detection currently only runs while the stream is open in a browser, because it lives inside the streaming loop. 
- A normal webcam struggles in the dark, so the stairs need some light for detection to work at night.
- The model struggles to detect my dog when he isnt well lit or at an awkward angle
- On my Raspberry Pi 3B, the detection runs at around 1 or 2 times per second, so its a little slow.


## A disclaimer on the use of external sources

This project was my introduction to both the Raspberry Pi and more advanced C++ programming. I used AI (Claude) throughout to help me debug problems and help me write the code. I also used official Raspberry Pi documentation: https://www.raspberrypi.com/documentation/ and other online sources for the setup.
