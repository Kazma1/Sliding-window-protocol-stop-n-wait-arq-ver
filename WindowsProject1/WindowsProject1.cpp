#include <windows.h>
#include <string>
#include <cstdlib>
#include <ctime>

enum SimState { STATE_IDLE, STATE_SENDING_DATA, STATE_PROCESSING, STATE_SENDING_ACK, STATE_TIMEOUT, STATE_FINISHED };

const int TOTAL_FRAMES = 5;
int currentFrame = 0;
SimState currentState = STATE_IDLE;
std::wstring statusText = L"Status: Idle";

bool dataWillBeLost = false;
bool ackWillBeLost = false;

int packetX = 50;
int packetY = 125;
bool isAckPacket = false;

const int BTN_START = 1;

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void UpdateSimulation(HWND hwnd);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    srand(static_cast<unsigned int>(time(0)));

    WNDCLASSW wc = { 0 };
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hInstance = hInstance;
    wc.lpszClassName = L"StopAndWaitWindow";
    wc.lpfnWndProc = WndProc;

    if (!RegisterClassW(&wc)) return -1;

    HWND hwnd = CreateWindowW(L"StopAndWaitWindow", L"Stop-and-Wait ARQ Desktop Simulator",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        100, 100, 750, 320,
        NULL, NULL, hInstance, NULL);

    MSG msg = { 0 };
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    HDC hdc;
    PAINTSTRUCT ps;

    switch (msg) {
    case WM_CREATE:
        CreateWindowW(L"Button", L"Start Simulation",
            WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
            300, 20, 150, 35,
            hwnd, (HMENU)BTN_START, NULL, NULL);
        break;

    case WM_COMMAND:
        if (LOWORD(wp) == BTN_START) {
            if (currentState == STATE_IDLE || currentState == STATE_FINISHED) {
                currentFrame = 0;
                currentState = STATE_SENDING_DATA;
                packetX = 100;
                isAckPacket = false;

                dataWillBeLost = (rand() % 100 < 20);
                ackWillBeLost = false;

                statusText = dataWillBeLost ? L"Sender: Transmitting Data Packet... [LOSS DETECTED!]" : L"Sender: Transmitting Data Packet...";
                EnableWindow(GetDlgItem(hwnd, BTN_START), FALSE);
                SetTimer(hwnd, 1, 30, NULL);
            }
        }
        break;

    case WM_TIMER:
        UpdateSimulation(hwnd);
        InvalidateRect(hwnd, NULL, TRUE);
        break;

    case WM_PAINT: {
        hdc = BeginPaint(hwnd, &ps);

        HBRUSH hSenderBrush;
        if (currentState == STATE_TIMEOUT || (currentState == STATE_SENDING_DATA && dataWillBeLost)) {
            hSenderBrush = CreateSolidBrush(RGB(243, 139, 168));
        }
        else if (currentState == STATE_SENDING_DATA) {
            hSenderBrush = CreateSolidBrush(RGB(200, 255, 200));
        }
        else {
            hSenderBrush = CreateSolidBrush(RGB(240, 240, 240)); 
        }

        SelectObject(hdc, hSenderBrush);
        Rectangle(hdc, 30, 80, 180, 220);
        TextOutW(hdc, 65, 90, L"[ SENDER ]", 10);
        DeleteObject(hSenderBrush);

        for (int i = 0; i < TOTAL_FRAMES; i++) {
            HBRUSH hFrameBrush;
            if (i < currentFrame) hFrameBrush = CreateSolidBrush(RGB(166, 227, 161));
            else if (i == currentFrame && (currentState == STATE_TIMEOUT || dataWillBeLost)) hFrameBrush = CreateSolidBrush(RGB(243, 139, 168));
            else if (i == currentFrame) hFrameBrush = CreateSolidBrush(RGB(249, 226, 175));
            else hFrameBrush = CreateSolidBrush(RGB(200, 200, 200));

            SelectObject(hdc, hFrameBrush);
            Rectangle(hdc, 40 + (i * 24), 150, 60 + (i * 24), 175);
            std::wstring fNum = std::to_wstring(i);
            TextOutW(hdc, 46 + (i * 24), 153, fNum.c_str(), fNum.length());
            DeleteObject(hFrameBrush);
        }

        HBRUSH hRecvBrush;
        if (currentState == STATE_SENDING_ACK && ackWillBeLost) {
            hRecvBrush = CreateSolidBrush(RGB(243, 139, 168)); 
        }
        else if (currentState == STATE_PROCESSING || currentState == STATE_SENDING_ACK) {
            hRecvBrush = CreateSolidBrush(RGB(200, 255, 200)); 
        }
        else {
            hRecvBrush = CreateSolidBrush(RGB(240, 240, 240)); 
        }

        SelectObject(hdc, hRecvBrush);
        Rectangle(hdc, 540, 80, 690, 220);
        TextOutW(hdc, 570, 90, L"[ RECEIVER ]", 12);
        DeleteObject(hRecvBrush);

        for (int i = 0; i < TOTAL_FRAMES; i++) {
            HBRUSH hFrameBrush = CreateSolidBrush(i < currentFrame ? RGB(166, 227, 161) : RGB(200, 200, 200));
            SelectObject(hdc, hFrameBrush);
            Rectangle(hdc, 550 + (i * 24), 150, 570 + (i * 24), 175);
            std::wstring fNum = std::to_wstring(i);
            TextOutW(hdc, 556 + (i * 24), 153, fNum.c_str(), fNum.length());
            DeleteObject(hFrameBrush);
        }

        if (currentState == STATE_SENDING_DATA || currentState == STATE_SENDING_ACK) {
            HBRUSH hPktBrush = CreateSolidBrush(isAckPacket ? RGB(166, 227, 161) : RGB(249, 226, 175));
            SelectObject(hdc, hPktBrush);
            RoundRect(hdc, packetX, packetY, packetX + 65, packetY + 25, 5, 5);
            std::wstring pktLabel = isAckPacket ? L"ACK " + std::to_wstring(currentFrame) : L"frame " + std::to_wstring(currentFrame);
            TextOutW(hdc, packetX + 10, packetY + 5, pktLabel.c_str(), pktLabel.length());
            DeleteObject(hPktBrush);
        }

        SetTextColor(hdc, RGB(0, 0, 0));
        SetBkMode(hdc, TRANSPARENT);
        TextOutW(hdc, 30, 245, statusText.c_str(), statusText.length());

        EndPaint(hwnd, &ps);
        break;
    }
    case WM_DESTROY:
        KillTimer(hwnd, 1);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    return 0;
}

void UpdateSimulation(HWND hwnd) {
    if (currentState == STATE_SENDING_DATA) {
        packetX += 8;
        if (packetX >= 540) {
            if (dataWillBeLost) {
                statusText = L"Error: Packet Lost! Timeout triggered.";
                currentState = STATE_TIMEOUT;
                KillTimer(hwnd, 1);
                SetTimer(hwnd, 1, 60, NULL);
            }
            else {
                statusText = L"Receiver: Processing current frame...";
                currentState = STATE_PROCESSING;
                KillTimer(hwnd, 1);
                SetTimer(hwnd, 1, 60, NULL);
            }
        }
    }
    else if (currentState == STATE_PROCESSING) {
        currentState = STATE_SENDING_ACK;
        isAckPacket = true;
        packetX = 540;

        ackWillBeLost = (rand() % 100 < 20);

        statusText = ackWillBeLost ? L"Receiver: Dispatching back ACK... [LOSS DETECTED!]" : L"Receiver: Dispatching back ACK...";
        KillTimer(hwnd, 1);
        SetTimer(hwnd, 1, 30, NULL);
    }
    else if (currentState == STATE_SENDING_ACK) {
        packetX -= 8;
        if (packetX <= 180) {
            if (ackWillBeLost) {
                statusText = L"Error: ACK Lost! Triggering timeout...";
                currentState = STATE_TIMEOUT;
                KillTimer(hwnd, 1);
                SetTimer(hwnd, 1, 60, NULL);
            }
            else {
                statusText = L"Success! Shifting to next frame...";
                currentFrame++;

                KillTimer(hwnd, 1);
                if (currentFrame >= TOTAL_FRAMES) {
                    currentState = STATE_FINISHED;
                    statusText = L"Success: All queued frames delivered perfectly!";
                    EnableWindow(GetDlgItem(hwnd, BTN_START), TRUE);
                }
                else {
                    currentState = STATE_SENDING_DATA;
                    isAckPacket = false;
                    packetX = 100;

                    dataWillBeLost = (rand() % 100 < 20);
                    ackWillBeLost = false;

                    statusText = dataWillBeLost ? L"Sender: Transmitting Data Packet... [LOSS DETECTED!]" : L"Sender: Transmitting Data Packet...";
                    SetTimer(hwnd, 1, 60, NULL);
                }
            }
        }
    }
    else if (currentState == STATE_TIMEOUT) {
        currentState = STATE_SENDING_DATA;
        isAckPacket = false;
        packetX = 100;

        dataWillBeLost = (rand() % 100 < 20);
        ackWillBeLost = false;

        statusText = dataWillBeLost ? L"Retransmitting frame... [LOSS DETECTED!]" : L"Retransmitting frame...";
        KillTimer(hwnd, 1);
        SetTimer(hwnd, 1, 30, NULL);
    }
}