SnapRLC is a high-performance desktop application developed in C++ that serves as a bridge between digital signal processing and physical circuit design. Built using the Dear ImGui framework for a streamlined user interface and ImPlot for real-time data visualization, the software is designed to handle complex engineering calculations with efficiency.

**Key Technical Features:**

**Custom Math Engine:** A dedicated core designed to process signal data and RLC component values with high precision.

**Circuit Asset Library:** An integrated repository of electronic components and symbols, facilitating the rapid modeling of circuit architectures.

**Real-Time DSP:** Tools for analyzing output audio signal and calculating filter response, providing immediate visual feedback on circuit performance.

**Hardware Integration:** Specialized focus on filter modeling applications for power electronics, amplifiers and high-power charging modules.

The software aims to simplify the workflow for engineers and developers by providing a unified environment for hardware and software synthesis of filters.

The following is a guide to GitHub repository of this project:

1.The Assets folder contains basic GUI elements, images and circuit diagrams.

2.The "GLFW" folder in "include" folder contains OpenGL libraries used while compilation of GUI structure.

3.The "legacy" folder contains the initial CLI base of the program and its source code modules divided into different files.

4.The "lib" folder contains libraries of Dear ImGUI and ImPlot which were used in the build of GUI.

5.The "setup" folder contains the fully finished and distribution ready setup.exe file to install snapRLC on your own computer.

6.The main directory contains the compiled snapRLC software with dependencies, GUI source code and source files (modules divided into separate files).

