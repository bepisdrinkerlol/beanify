first time deploying an app so bear with me or something like that
this readme really is not too beginner friendly, so if you can't figure it ask some ai like chatgpt or claude
or alternatively contact me on discord if you want : bepisdrinkerlol_27567

if ur on something like arch linux or something other than ubuntu / windows there are no specific instructions for now
(if ur on arch u could probably do it by urself though or something like that maybe)

first install the dependencies for this app:

step 1:
    this link should prompt you to download a .exe that should install the gstreamer dependencies on your pc:
        https://gstreamer.freedesktop.org/data/pkg/windows/1.28.1/mingw/gstreamer-1.0-mingw-x86_64-1.28.1.exe

    on ubuntu open a terminal and run these commands:
    sudo apt install libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev
    sudo apt install gstreamer1.0-plugins-base gstreamer1.0-plugins-good gstreamer1.0-plugins-bad gstreamer1.0-plugins-ugly

step 2:
    follow these instructions for installing gtk3 dependencies on your pc:
        on windows:
        https://www.gtk.org/docs/installations/windows/#using-gtk-from-msys2-packages

        on ubuntu open terminal and run:
        sudo apt install libgtk-3-dev


step 3:
    after following the above instructions for windows correctly, you should have a MSYS2 MinGW64 terminal installed, 
    open it and run the following commands:
        pacman -S mingw-w64-x86_64-gcc
        pacman -S mingw-w64-x86_64-make
        pacman -S mingw-w64-x86_64-pkg-config
        pacman -S mingw-w64-x86_64-gtk3
        pacman -S mingw-w64-x86_64-gstreamer
        pacman -S mingw-w64-x86_64-gst-plugins-base
        pacman -S mingw-w64-x86_64-curl
        pacman -S mingw-w64-x86_64-cjson

    for ubuntu open terminal and run:
        sudo apt install libcurl4-openssl-dev
        sudo apt install curl

step 4: after doing all of that heres compile commands for ubuntu and windows:

for ubuntu:
    gcc beanify.c -o beanify \
    $(pkg-config --cflags --libs gtk+-3.0 gstreamer-1.0 gstreamer-video-1.0) \
    -lcurl -lcjson -lm -pthread

for windows (INSIDE the MINGW terminal not in CMD):
    gcc beanify.c -o beanify.exe \
    $(pkg-config --cflags --libs gtk+-3.0 gstreamer-1.0 gstreamer-video-1.0) \
    -lcurl -lcjson -lm -pthread

step 5: install yt-dlp:
    for ubuntu:
    https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp_linux
    !!!IMPORTANT for ubuntu you have to do the following commands on the yt-dlp_linux file:
    sudo chmod a+x yt-dlp_linux
    mv -T yt-dlp_linux yt-dlp
    sudo cp yt-dlp /usr/bin/

    alternatively for ubuntu you can also install it elsewhere if you know what ur doing
    (make sure you can call it from any directory though like a typical system-installed program)

    for windows:
      https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe
      !!!IMPORTANT for windows you have to move this exe into the same folder where beanify.exe is

step 6: get cookies from chrome:
    basically if you don't use chrome you have to install it and login to some youtube account in a non-incognito tab
    and watch some videos so that yt-dlp functions properly (sometimes it asks for cookies)

step 7: run the program:
    on ubuntu:
        open a terminal, go into whatever directory you compiled beanify in and do ./beanify
    
    on windows:
        open a terminal, go into whatever directory you compiled beanify in and do beanify.exe


some more specific beginner-related notes:

    many programs do not work right-away, they require you to install many other things in order for them to work,
    the above steps attempt to guide you (the user) into installing the correct things in order for the program to work.

    step 4 is different from the rest of the steps, once you have completed all of the other steps, you have to do something
    called "compiling" the program, this requires you to open a terminal on your pc and
    run the commands specified in step 4, these have to be run in the directory where you downloaded beanify files
    once again if you are unsure what this means ask chatgpt

    if you compiled correctly now you can refer to step 5 to run the app 

    
optional but recommended:

    if ur on ubuntu copy the compiled beanify binary into ur /usr/bin/ so that you dont have to cd into
    the program's directory every time eg : cd "path/to/beanify" && sudo cp beanify /usr/bin/

    if ur own windows, you could probably drag the .exe into your desktop and then double click to run to make it easier to find/run every time

or something like that 