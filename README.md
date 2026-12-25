# RTR6-BlendGroup-017


## Start with a Windows graphics sample

The [Direct3D adapter sample](04-DirectX11/01-PrintDXInfo/01-SingleAdapter) shows how to query a graphics adapter with DXGI. It writes the adapter name, vendor and device IDs, and memory totals to `Log.txt` beside the executable.

Install Visual Studio or Visual Studio Build Tools with **Desktop development with C++** and a Windows SDK. From the repository root in an **x64 Native Tools Command Prompt for VS**, build and run the sample:

```cmd
cd 04-DirectX11\01-PrintDXInfo\01-SingleAdapter
cl.exe /nologo /c /EHsc D3D.cpp
rc.exe /nologo D3D.rc
link.exe /nologo D3D.obj D3D.res user32.lib gdi32.lib winmm.lib /SUBSYSTEM:Windows
D3D.exe
```

Close the sample window before opening `Log.txt`. The sample replaces that log on each run. If `cl.exe` or `rc.exe` is unavailable, check that the C++ workload and Windows SDK are installed and that you opened the Native Tools prompt.

For a comparison, see the [multiple-adapter sample](04-DirectX11/01-PrintDXInfo/02-MultipleAdapters). The [OpenGL examples](03-OpenGL) are organized by platform.

# Real Time Rendering Course

## Instructor: Dr. Vijay D. Gokhale

### Course Overview
The Real Time Rendering course, initiated by Dr. Vijay D. Gokhale, was established due to strong and proactive initiatives from students, particularly those working at nVidia. This course aims to provide comprehensive training in real-time rendering across multiple platforms without requiring prior technical knowledge.

### Key Features
- **No Technical Prerequisites**: No prior programming knowledge is required to enroll in this intensive course.
- **Flexible Duration**: 1.5 yrs, 18 months, The course has no declared time limit; it will continue until the syllabus is thoroughly completed, considering the needs of beginner candidates.
- **Multi-Platform Training**:
  - **OpenGL** on Windows, Linux, macOS (fixed function & programmable pipelines).
  - **OpenGL ES** on Android and iOS (mobile platforms).
  - **WebGL** for web applications.
  - **DirectX** on Windows desktop and mobile platforms.

### Expectations
- **Sincerity**: The only prerequisite for enrollment is a commitment to learning.
- **Schedule**: Classes are held every Saturday and Sunday, with an estimated duration of 15 months.
- **Attendance**: Attendance is compulsory and will be strictly monitored.
- **Assignments**: Weekly assignments and assessments will be conducted.

### Enrollment Statistics
A remarkable total of **216 candidates**, including approximately half working professionals, successfully enrolled in this unique course despite the philosophical and moral hurdles set by the instructor.

### Course Progress
As of now, the course has reached its quarter stage:
- 17 groups have been formed, each with a group leader and a unique name (e.g., "Render Group", "Pixel Group").
- The fixed function pipeline has been covered so far, with each group producing impressive demos that have garnered attention from both peers and professionals in computer science.

### Conclusion
This course represents a unique opportunity to master essential skills in computer science, particularly coding, under the guidance of an outstanding programmer. Participants are finding great value in their learning experience, with real-time rendering outputs being seen as the icing on the cake.

