# SnapRLC

> A high-performance desktop application bridging digital signal processing and physical circuit design.

## Overview
Developed in C++, SnapRLC utilizes the **Dear ImGui** framework for a streamlined user interface and **ImPlot** for real-time data visualization. The software is purpose-built to handle complex engineering calculations with maximum efficiency. It aims to simplify the workflow for engineers and developers by providing a unified environment for the hardware and software synthesis of filters.

## Key Technical Features

* **Custom Math Engine:** A dedicated core designed to process signal data and RLC component values with high precision.
* **Circuit Asset Library:** An integrated repository of electronic components and symbols, facilitating the rapid modeling of circuit architectures.
* **Real-Time DSP:** Tools for analyzing output audio signals and calculating filter responses, providing immediate visual feedback on circuit performance.
* **Hardware Integration:** Specialized focus on filter modeling applications for power electronics, amplifiers, and high-power charging modules.

## Repository Structure

The following is a guide to navigating the directories in this project:

* 📁 **`Assets/`** — Contains basic GUI elements, images, and circuit diagrams.
* 📁 **`include/GLFW/`** — Contains OpenGL libraries used during the compilation of the GUI structure.
* 📁 **`legacy/`** — Contains the initial CLI base of the program and its source code modules divided into different files.
* 📁 **`lib/`** — Contains the Dear ImGui and ImPlot libraries used in the build of the GUI.
* 📁 **`setup/`** — Contains the fully finished and distribution-ready `setup.exe` file to install SnapRLC on your local machine.
* 📄 **`Main Directory`** — Contains the compiled SnapRLC software with dependencies, GUI source code, and source files (modules divided into separate files).
