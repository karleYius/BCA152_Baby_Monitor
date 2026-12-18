# ESP32-S3 Real-Time Baby Cry Monitoring System

## Project Overview

The **ESP32-S3 Real-Time Baby Cry Monitoring System** is an embedded IoT project that detects possible baby crying through audio classification.

It uses an ESP32-S3 DevKit V1 and an INMP441 microphone to capture surrounding sounds. The audio is processed using a trained Edge Impulse model that classifies sounds into two categories: **crying** and **noise**.

The system uses FreeRTOS to manage its different operations, including audio capture, machine learning, and network communication. It also integrates ESP RainMaker for remote monitoring and mobile notifications.

The main goal of this project is to demonstrate how machine learning, real-time processing, and IoT can work together in an embedded system.

