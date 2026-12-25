#include <windows.h>
#include <stdio.h>
#include <thread>
#include <atomic>
std::atomic<bool> stopped{false}; int updates=0, rounds=0, msgs=0;
LRESULT CALLBACK P(HWND h,UINT m,WPARAM w,LPARAM l){ if(m==WM_USER+1) ++msgs; return DefWindowProc(h,m,w,l);}
HWND win=0;
void loop(){ WNDCLASSEXA c{}; c.cbSize=sizeof c; c.lpszClassName="x"; c.lpfnWndProc=P; RegisterClassExA(&c); win=CreateWindowExA(0,"x","x",0,0,0,0,0,0,0,0,0);
 constexpr ULONGLONG updateInterval=200; ULONGLONG nextUpdate=GetTickCount64()+updateInterval;
 while(!stopped){ ++rounds; MSG msg; if(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessage(&msg);continue;}
  const ULONGLONG now=GetTickCount64(); if(now>=nextUpdate){++updates;nextUpdate=now+updateInterval;}
  MsgWaitForMultipleObjectsEx(0,nullptr,(DWORD)(nextUpdate-now),QS_ALLINPUT,MWMO_INPUTAVAILABLE);} }
int main(){ std::thread t(loop); Sleep(500); int r=rounds,u=updates; Sleep(3000); printf("3 s idle: %d rounds, %d updates\n",rounds-r,updates-u);
 u=updates; for(int i=0;i<300;i++){PostMessage(win,WM_USER+1,0,0);Sleep(10);} printf("3 s with 300 messages: %d received, %d updates\n",msgs,updates-u);
 ULONGLONG a=GetTickCount64(); stopped=true; PostMessage(win,WM_QUIT,0,0); t.join(); printf("stop after %d ms\n",(int)(GetTickCount64()-a)); }
