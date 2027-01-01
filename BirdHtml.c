#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>


#define ID_TAB 102
#define MAX_SEKME 15

typedef struct {
    char ad[64];
    char yol[260];#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>


#define ID_TAB 102
#define MAX_SEKME 15

typedef struct {
    char ad[64];
    char yol[260];
    char *icerik;
} Sekme;

Sekme sekmeler[MAX_SEKME];
int sekmeSayisi = 0;
int aktifSekme = 0;
HBRUSH hArkaPlanFircasi = NULL;
HWND hTab;

#define ID_EDIT 		101
#define ID_YENI   	    201
#define ID_AC       	202
#define ID_KAYDET    	203
#define ID_SEKME_KAPAT  204
#define ID_CHROME   	301
#define ID_EDGE     	302
#define ID_FIREFOX   	303

// Global'lere öncelik
char aktifDosya[260] = "index.html";
HWND hEdit;
HFONT hFont;

int CSSveyaJSMi(void) {
    const char *uzanti = strrchr(aktifDosya, '.');
    if (uzanti) {
        if (_stricmp(uzanti, ".css") == 0 || _stricmp(uzanti, ".js") == 0) {
            return 1;
        }
    }
    return 0;
}

int DosyaSecPenceresi(HWND hwnd, char* yol, int kaydetModu) {
    OPENFILENAMEA ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = yol;
    ofn.nMaxFile = 260;
    ofn.lpstrFilter = "Tum Dosyalar (*.*)\0*.*\0HTML Dosyalari (*.html)\0*.html\0CSS Dosyalari (*.css)\0*.css\0JS Dosyalari (*.js)\0*.js\0C Dosyalari (*.c)\0*.c\0";
    ofn.Flags = kaydetModu ? OFN_OVERWRITEPROMPT : (OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST);

    return kaydetModu ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
}

char* SatirSonuDuzelt(const char* metin) {
    int len = strlen(metin);
    char* yeni = (char*)malloc(len * 2 + 1);
    if (!yeni) return NULL;
    int j = 0;
    for (int i = 0; i < len; i++) {
        if (metin[i] == '\r') {
            yeni[j++] = '\r';
            yeni[j++] = '\n';
            if (metin[i + 1] == '\n') i++; // Zaten \r\n ise çift satır atlamasın
        } 
        else if (metin[i] == '\n') {
            yeni[j++] = '\r';
            yeni[j++] = '\n';
        } 
        else {
            yeni[j++] = metin[i];
        }
    }
    yeni[j] = '\0';
    return yeni;
}



void DosyadanYukle(HWND hwnd, const char* yol) {
    FILE* f = fopen(yol, "rb");
    if (f) {
        fseek(f, 0, SEEK_END);
        long boyut = ftell(f);
        if (boyut < 0) {
            fclose(f);
            return;
        }
        fseek(f, 0, SEEK_SET);
        char* buf = (char*)malloc(boyut + 1);
        if (buf) {
            fread(buf, 1, boyut, f);
            buf[boyut] = '\0';
            char* duzgun = SatirSonuDuzelt(buf);
            if (duzgun) {
                SetWindowTextW(hwnd, duzgun);
                free(duzgun);
            } else {
                SetWindowTextW(hwnd, buf);
            }
            free(buf);
        }
        fclose(f);
    }
}

void SekmeMetniniKaydet(int index) {
    if (index < 0 || index >= sekmeSayisi) return;
    int len = GetWindowTextLengthW(hEdit);
    if (sekmeler[index].icerik) free(sekmeler[index].icerik);
    sekmeler[index].icerik = (char*)malloc(len + 1);
    if (sekmeler[index].icerik) {
        GetWindowTextW(hEdit, sekmeler[index].icerik, len + 1);
    }
}

void SekmeyeGec(HWND hwnd, int yeniIndex) {
    if (yeniIndex < 0 || yeniIndex >= sekmeSayisi) return;
    SekmeMetniniKaydet(aktifSekme);
    aktifSekme = yeniIndex;
    SendMessageW(hTab, TCM_SETCURSEL, aktifSekme, 0);
    SetWindowTextW(hEdit, sekmeler[aktifSekme].icerik ? sekmeler[aktifSekme].icerik : "");
    strcpy(aktifDosya, sekmeler[aktifSekme].yol);
    SetWindowTextW(hwnd, sekmeler[aktifSekme].ad);
}

void YeniSekmeEkle(HWND hwnd, const char* ad, const char* yol, const char* baslangicMetni) {
    if (sekmeSayisi >= MAX_SEKME) {
        MessageBoxW(hwnd, "En fazla 15 sekme acabilirsiniz!", "BirdHtml", MB_OK);
        return;
    }
    if (sekmeSayisi > 0) SekmeMetniniKaydet(aktifSekme);

    const char *dosyaAdi = yol;
    const char *sonEgik = strrchr(yol, '\\');
    if (sonEgik != NULL) {
        dosyaAdi = sonEgik + 1;
    }

    int idx = sekmeSayisi++;
    strncpy(sekmeler[idx].ad, dosyaAdi, sizeof(sekmeler[idx].ad) - 1);
    sekmeler[idx].ad[sizeof(sekmeler[idx].ad) - 1] = '\0';
    strncpy(sekmeler[idx].yol, yol, sizeof(sekmeler[idx].yol) - 1);
    sekmeler[idx].yol[sizeof(sekmeler[idx].yol) - 1] = '\0';
    sekmeler[idx].icerik = strdup(baslangicMetni);

    TCITEMA tie = {0};
    tie.mask = TCIF_TEXT;
    tie.pszText = sekmeler[idx].ad;
    SendMessageW(hTab, TCM_INSERTITEMA, idx, (LPARAM)&tie);

    aktifSekme = idx;
    SendMessageW(hTab, TCM_SETCURSEL, aktifSekme, 0);
    SetWindowTextW(hEdit, sekmeler[aktifSekme].icerik ? sekmeler[aktifSekme].icerik : "");
    strcpy(aktifDosya, sekmeler[aktifSekme].yol);
    SetWindowTextW(hwnd, sekmeler[aktifSekme].ad);
}

void AktifSekmeyiKapat(HWND hwnd) {
    if (sekmeSayisi <= 1) return;

    if (sekmeler[aktifSekme].icerik) {
        free(sekmeler[aktifSekme].icerik);
        sekmeler[aktifSekme].icerik = NULL;
    }

    for (int i = aktifSekme; i < sekmeSayisi - 1; i++) {
        sekmeler[i] = sekmeler[i + 1];
    }
    sekmeSayisi--;

    SendMessageW(hTab, TCM_DELETEITEM, aktifSekme, 0);

    if (aktifSekme >= sekmeSayisi) {
        aktifSekme = sekmeSayisi - 1;
    }

    SendMessageW(hTab, TCM_SETCURSEL, aktifSekme, 0);
    SetWindowTextW(hEdit, sekmeler[aktifSekme].icerik ? sekmeler[aktifSekme].icerik : "");
    strcpy(aktifDosya, sekmeler[aktifSekme].yol);
    SetWindowTextW(hwnd, sekmeler[aktifSekme].ad);
}

WNDPROC wpOrigEditProc;

void AkilliEnter(HWND hwnd) {
    DWORD start, end;
    SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);

    int lineIdx = SendMessage(hwnd, EM_LINEFROMCHAR, start, 0);
    int lineStart = SendMessage(hwnd, EM_LINEINDEX, lineIdx, 0);

    char lineBuf[1024] = {0};
    *(WORD*)lineBuf = sizeof(lineBuf) - 1;
    int copied = SendMessage(hwnd, EM_GETLINE, lineIdx, (LPARAM)lineBuf);
    lineBuf[copied] = '\0';

    char indent[256] = {0};
    int i = 0, j = 0;
    while (lineBuf[i] == ' ' || lineBuf[i] == '\t') {
        if (lineBuf[i] == '\t') {
            strcat(indent, "    ");
            j += 4;
        } else {
            indent[j++] = ' ';
            indent[j] = '\0';
        }
        i++;
    }

    char prevChar = (start > lineStart && (start - lineStart - 1) < copied) ? lineBuf[start - lineStart - 1] : 0;
    if (prevChar == '{' || (prevChar == '>')) {
        strcat(indent, "    ");
    }

    char insertText[300];
    snprintf(insertText, sizeof(insertText), "\r\n%s", indent);
    SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)insertText);
}

void DosyayaKaydet(HWND hwnd, const char* dosyaAdi) {
    int len = GetWindowTextLength(hwnd);
    char* buf = (char*)malloc(len + 1);
    if (buf) {
        GetWindowText(hwnd, buf, len + 1);
        FILE* f = fopen(dosyaAdi, "wb");
        if (f) {
            fwrite(buf, 1, len, f);
            fclose(f);
        }
        free(buf);
    }
}

int KapanmayanEtiketMi(const char* etiket) {
    const char* liste[] = {
        "area", "base", "br", "col", "embed", "hr", "img", 
        "input", "link", "meta", "param", "source", "track", "wbr"
    };
    int toplam = sizeof(liste) / sizeof(liste[0]);

    for (int i = 0; i < toplam; i++) {
        if (_stricmp(etiket, liste[i]) == 0) {
            return 1;
        }
    }
    return 0;
}
int AktifSatiriAl(HWND hwnd, char* satirBuf, int maxBoyut, int* satirIciImlec) {
    DWORD start, end;
    SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
    int satirIdx = SendMessage(hwnd, EM_LINEFROMCHAR, start, 0);
    int satirBaslangic = SendMessage(hwnd, EM_LINEINDEX, satirIdx, 0);

    *(WORD*)satirBuf = maxBoyut - 1;
    int kopyalanan = SendMessage(hwnd, EM_GETLINE, satirIdx, (LPARAM)satirBuf);
    satirBuf[kopyalanan] = '\0';

    *satirIciImlec = (int)(start - satirBaslangic);
    return kopyalanan;
}


LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CHAR) {
        char ch = (char)wParam;
        const char* pair = NULL;

        if (ch == '"') pair = "\"\"";
        else if (ch == '\'') pair = "''";
        else if (ch == '(') pair = "()";
        else if (ch == '{') pair = "{}";
        else if (ch == '[') pair = "[]";

        if (pair != NULL) {
            SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)pair);
            DWORD start, end;
            SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            SendMessage(hwnd, EM_SETSEL, start - 1, start - 1);
            return 0;
        }

        if (ch == '\t') {
            SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)"    ");
            return 0;
        }

        if (ch == '*' && !CSSveyaJSMi()) {
            // opsiyonel, HTML'de normal davranış
        }
        if (ch == '*' && CSSveyaJSMi()) {
            DWORD start, end;
            SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            if (start > 0) {
                char onceki[2] = {0};
                int len = GetWindowTextLength(hwnd);
                char *buf = (char*)malloc(len + 1);
                if (buf) {
                    GetWindowText(hwnd, buf, len + 1);
                    onceki[0] = buf[start - 1];
                    if (onceki[0] == '/') {
                        SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)"*/");
                        DWORD yeni;
                        SendMessage(hwnd, EM_GETSEL, (WPARAM)&yeni, (LPARAM)&end);
                        SendMessage(hwnd, EM_SETSEL, yeni - 2, yeni - 2);
                        free(buf);
                        return 0;
                    }
                    free(buf);
                }
            }
        }

        if (ch == '!') {
            DWORD start, end;
            SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            if (!CSSveyaJSMi() && start >= 6) {
                int len = GetWindowTextLength(hwnd);
                char *buf = (char*)malloc(len + 1);
                if (buf) {
                    GetWindowText(hwnd, buf, len + 1);
                    if (strncmp(buf + start - 6, "htmis!", 6) == 0) {
                        SendMessage(hwnd, EM_SETSEL, start - 6, start);
                        const char *iskelet =
                            "<!DOCTYPE html>\r\n"
                            "<html lang=\"en\">\r\n"
                            "<head>\r\n"
                            "    <meta charset=\"UTF-8\">\r\n"
                            "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\r\n"
                            "    <title>Document</title>\r\n"
                            "    <style>\r\n"
                            "        \r\n"
                            "    </style>\r\n"
                            "</head>\r\n"
                            "<body>\r\n"
                            "    \r\n"
                            "    <script>\r\n"
                            "        \r\n"
                            "    </script>\r\n"
                            "</body>\r\n"
                            "</html>";
                        SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)iskelet);
                        free(buf);
                        return 0;
                    }
                    free(buf);
                }
            }
        }

        if (ch == '\r') {
            AkilliEnter(hwnd);
            return 0;
        }

        if (ch == '>' && !CSSveyaJSMi()) {
            char sat[1024];
            int pos = 0;
            AktifSatiriAl(hwnd, sat, 1024, &pos);

            int sol = pos - 1;
            while (sol >= 0 && sat[sol] != '<' && sat[sol] != '>') {
                sol--;
            }

            if (sol >= 0 && sat[sol] == '<' && sat[sol + 1] != '/' && sat[sol + 1] != '!' && pos > 0 && sat[pos - 1] != '/') {
                char etiket[64] = {0};
                int j = 0;
                int k = sol + 1;
                while (k < pos && sat[k] != ' ' && j < 60) {
                    etiket[j++] = sat[k++];
                }
                etiket[j] = '\0';

                if (j > 0 && !KapanmayanEtiketMi(etiket)) {
                    char kapanis[80];
                    snprintf(kapanis, sizeof(kapanis), "></%s>", etiket);
                    SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)kapanis);

                    DWORD yeniPos, end;
                    SendMessage(hwnd, EM_GETSEL, (WPARAM)&yeniPos, (LPARAM)&end);
                    int geriAdim = j + 3;
                    SendMessage(hwnd, EM_SETSEL, yeniPos - geriAdim, yeniPos - geriAdim);
                    return 0;
                }
            }
        }
    }
    else if (msg == WM_PASTE) {
        if (OpenClipboard(hwnd)) {
            HANDLE hData = GetClipboardData(CF_TEXT);
            if (hData) {
                char* panoMetin = (char*)GlobalLock(hData);
                if (panoMetin) {
                    char* duzgun = SatirSonuDuzelt(panoMetin);
                    if (duzgun) {
                        SendMessageW(hwnd, EM_REPLACESEL, TRUE, (LPARAM)duzgun);
                        free(duzgun);
                    }
                    GlobalUnlock(hData);
                }
            }
            CloseClipboard();
        }
        return 0; // Standart yapıştırmayı durdur, bizim düzelttiğimizi yapıştır
    }

    else if (msg == WM_KEYDOWN) {
    	if (wParam == 'A' && (GetKeyState(VK_CONTROL) & 0x8000)) {
        	SendMessage(hwnd, EM_SETSEL, 0, -1);
        	return 0;
    	}
        if (wParam == VK_BACK) {
            DWORD start, end;
            SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);

            if (start == end && start > 0) {
                int len = GetWindowTextLength(hwnd);
                char *buf = (char*)malloc(len + 1);
                if (buf) {
                    GetWindowText(hwnd, buf, len + 1);
                    char sol = buf[start - 1];
                    char sag = buf[start];

                    if ((sol == '"' && sag == '"') ||
                        (sol == '\'' && sag == '\'') ||
                        (sol == '(' && sag == ')') ||
                        (sol == '{' && sag == '}') ||
                        (sol == '[' && sag == ']')) {
                        SendMessage(hwnd, EM_SETSEL, start - 1, start + 1);
                        SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)"");
                        free(buf);
                        return 0;
                    }
                    free(buf);
                }
            }
        }

		if (wParam == VK_F5) {
  		   DosyayaKaydet(hwnd, aktifDosya);
   		   ShellExecuteW(NULL, "open", aktifDosya, NULL, NULL, SW_SHOWNORMAL);
 		   return 0;
		}


        if (wParam == 'S' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            char dosyaYolu[MAX_PATH] = "";
            OPENFILENAMEA ofn = {0};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFile = dosyaYolu;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrFilter = "Tum Dosyalar (*.*)\0*.*\0HTML Dosyalari (*.html)\0*.html\0CSS Dosyalari (*.css)\0*.css\0JS Dosyalari (*.js)\0*.js\0";
            ofn.Flags = OFN_OVERWRITEPROMPT;
            if (GetSaveFileNameW(&ofn)) {
                DosyayaKaydet(hwnd, dosyaYolu);
                strcpy(aktifDosya, dosyaYolu);
                strcpy(sekmeler[aktifSekme].yol, dosyaYolu);
                char *ad = strrchr(dosyaYolu, '\\');
                if (ad) ad++; else ad = dosyaYolu;
                strncpy(sekmeler[aktifSekme].ad, ad, sizeof(sekmeler[aktifSekme].ad) - 1);
                sekmeler[aktifSekme].ad[sizeof(sekmeler[aktifSekme].ad) - 1] = '\0';
                TCITEMA tie = {0};
                tie.mask = TCIF_TEXT;
                tie.pszText = sekmeler[aktifSekme].ad;
                SendMessageW(hTab, TCM_SETITEMA, aktifSekme, (LPARAM)&tie);
                SetWindowTextW(GetParent(hwnd), sekmeler[aktifSekme].ad);
            }
            return 0;
        }

        if (wParam == 'W' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            AktifSekmeyiKapat(GetParent(hwnd));
            return 0;
        }
    }
        LRESULT res = CallWindowProc(wpOrigEditProc, hwnd, msg, wParam, lParam);

    if (msg == WM_KEYUP || msg == WM_MOUSEWHEEL || msg == WM_VSCROLL || msg == WM_CHAR || msg == WM_PASTE || msg == WM_KEYDOWN) {
        RECT solSerit = { 0, 28, 50, 2000 };
        InvalidateRect(GetParent(hwnd), &solSerit, TRUE);
    }

    return res;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HMENU hMenu = CreateMenu();
            HMENU hDosya = CreatePopupMenu();
            AppendMenuW(hDosya, MF_STRING, ID_YENI, "Yeni Sekme / Dosya");
            AppendMenuW(hDosya, MF_STRING, ID_AC, "Dosya Ac...");
            AppendMenuW(hDosya, MF_STRING, ID_KAYDET, "Farkli Kaydet...");
            AppendMenuW(hDosya, MF_STRING, ID_SEKME_KAPAT, "Sekmeyi Kapat");

            HMENU hTarayici = CreatePopupMenu();
            AppendMenuW(hTarayici, MF_STRING, ID_CHROME, "Google Chrome'da Ac");
            AppendMenuW(hTarayici, MF_STRING, ID_EDGE, "Microsoft Edge'de Ac");
            AppendMenuW(hTarayici, MF_STRING, ID_FIREFOX, "Firefox'ta Ac");

            AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hDosya, "Dosya");
            AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hTarayici, "Tarayicida Ac");
            SetMenu(hwnd, hMenu);

            InitCommonControls();
            hTab = CreateWindowExW(0, WC_TABCONTROLA, "", WS_CHILD | WS_VISIBLE | TCS_TABS,
                0, 0, 800, 28, hwnd, (HMENU)ID_TAB, GetModuleHandle(NULL), NULL);

            hEdit = CreateWindowEx(
                0, "EDIT", "",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN,
                50, 28, 750, 572,
                hwnd, (HMENU)ID_EDIT, GetModuleHandle(NULL), NULL
            );
            SendMessage(hEdit, EM_SETLIMITTEXT, 10000000, 0);
            wpOrigEditProc = (WNDPROC)SetWindowLongPtr(hEdit, GWLP_WNDPROC, (LONG_PTR)EditSubclassProc);

            hFont = CreateFontW(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");
            hArkaPlanFircasi = CreateSolidBrush(RGB(30, 30, 30));
            SendMessage(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessage(hTab, WM_SETFONT, (WPARAM)hFont, TRUE);

            YeniSekmeEkle(hwnd, "index.html", "index.html", "");
            SetFocus(hEdit);
            break;
        }
        case WM_PAINT: {
        	PAINTSTRUCT ps;
        	
        	HDC hdc = BeginPaint(hwnd, &ps);
        	RECT rc; GetClientRect(hwnd, &rc);
        	RECT solSerit = { 0, 28, 50, rc.bottom };
        	HBRUSH firca = CreateSolidBrush(RGB(25, 25, 25));
        	
        	FillRect(hdc, &solSerit, firca);
        	DeleteObject(firca);
        	SelectObject(hdc, hFont);
        	SetBkMode(hdc, TRANSPARENT);
        	SetTextColor(hdc, RGB(130, 130, 130));
        	TEXTMETRIC tm; GetTextMetrics(hdc, &tm);
        	
        	int ilkSatir = SendMessage(hEdit, EM_GETFIRSTVISIBLELINE, 0, 0);
        	int toplamSatir = SendMessage(hEdit, EM_GETLINECOUNT, 0, 0);
        	
        	int y = 28;
        	int satir = ilkSatir;
        	
        	while (y < rc.bottom && satir < toplamSatir) {
        		char buf[16];
        		
        		sprintf(buf, "%d", satir + 1);
        		TextOutW(hdc, 10, y, buf, strlen(buf));
        		
        		y += tm.tmHeight;
        		satir++;
			}
			EndPaint(hwnd, &ps);
			break;
		}
        	
        case WM_NOTIFY: {
            LPNMHDR nm = (LPNMHDR)lParam;
            if (nm->idFrom == ID_TAB && nm->code == TCN_SELCHANGE) {
                int secilen = SendMessageW(hTab, TCM_GETCURSEL, 0, 0);
                SekmeyeGec(hwnd, secilen);
            }
            break;
        }
        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case ID_YENI: {
                    char yeniAd[32];
                    sprintf(yeniAd, "index %d.html", sekmeSayisi + 1);
                    YeniSekmeEkle(hwnd, yeniAd, yeniAd, "");
                    break;
                }
                case ID_AC: {
                    char secilenYol[260] = "";
                    if (DosyaSecPenceresi(hwnd, secilenYol, 0)) {
                        char *ad = strrchr(secilenYol, '\\');
                        if (ad) ad++; else ad = secilenYol;
                        YeniSekmeEkle(hwnd, ad, secilenYol, "");
                        DosyadanYukle(hEdit, secilenYol);
                        SekmeMetniniKaydet(aktifSekme);
                    }
                    break;
                }
                case ID_KAYDET: {
                    char secilenYol[260];
                    strcpy(secilenYol, aktifDosya);
                    if (DosyaSecPenceresi(hwnd, secilenYol, 1)) {
                        DosyayaKaydet(hEdit, secilenYol);
                        strcpy(aktifDosya, secilenYol);
                        strcpy(sekmeler[aktifSekme].yol, secilenYol);
                        char *ad = strrchr(secilenYol, '\\');
                        if (ad) ad++; else ad = secilenYol;
                        strncpy(sekmeler[aktifSekme].ad, ad, sizeof(sekmeler[aktifSekme].ad) - 1);
                        sekmeler[aktifSekme].ad[sizeof(sekmeler[aktifSekme].ad) - 1] = '\0';
                        TCITEMA tie = {0};
                        tie.mask = TCIF_TEXT;
                        tie.pszText = sekmeler[aktifSekme].ad;
                        SendMessageW(hTab, TCM_SETITEMA, aktifSekme, (LPARAM)&tie);
                        SetWindowTextW(hwnd, sekmeler[aktifSekme].ad);
                    }
                    break;
                }
		case ID_CHROME:
  		  	DosyayaKaydet(hEdit, aktifDosya);
    		ShellExecuteW(NULL, "open", "chrome.exe", aktifDosya, NULL, SW_SHOWNORMAL);
    		break;
		case ID_EDGE:
    		DosyayaKaydet(hEdit, aktifDosya);
    		ShellExecuteW(NULL, "open", "msedge.exe", aktifDosya, NULL, SW_SHOWNORMAL);
    		break;
		case ID_FIREFOX:
    		DosyayaKaydet(hEdit, aktifDosya);
    		ShellExecuteW(NULL, "open", "firefox.exe", aktifDosya, NULL, SW_SHOWNORMAL);
    		break;
    	case ID_SEKME_KAPAT:
    		AktifSekmeyiKapat(hwnd);
    		break;
    }
   	break;
}
        case WM_SIZE:
            MoveWindow(hTab, 0, 0, LOWORD(lParam), 28, TRUE);
            MoveWindow(hEdit, 50, 28, LOWORD(lParam) - 50, HIWORD(lParam) - 28, TRUE);
            break;
        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, RGB(230, 230, 230));
            SetBkColor(hdc, RGB(30, 30, 30));
            return (LRESULT)hArkaPlanFircasi;
        }
        case WM_DESTROY: {
            for (int i = 0; i < sekmeSayisi; i++) {
                if (sekmeler[i].icerik) {
                    free(sekmeler[i].icerik);
                    sekmeler[i].icerik = NULL;
                }
            }
            if (hArkaPlanFircasi) DeleteObject(hArkaPlanFircasi);
            PostQuitMessage(0);
            break;
        }
        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int main() {
    HINSTANCE hInstance = GetModuleHandle(NULL);
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "BirdHtmlClass";
    wc.hCursor = LoadCursor(NULL, IDC_IBEAM);

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0, "BirdHtmlClass", "BirdHtml v0.3 - [F5: Tarayicida Ac | Ctrl+S: Kaydet]",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 900, 650,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
    char *icerik;
} Sekme;

Sekme sekmeler[MAX_SEKME];
int sekmeSayisi = 0;
int aktifSekme = 0;
HBRUSH hArkaPlanFircasi = NULL;
HWND hTab;

#define ID_EDIT 		101
#define ID_YENI   	    201
#define ID_AC       	202
#define ID_KAYDET    	203
#define ID_SEKME_KAPAT  204
#define ID_CHROME   	301
#define ID_EDGE     	302
#define ID_FIREFOX   	303

// Global'lere öncelik
char aktifDosya[260] = "index.html";
HWND hEdit;
HFONT hFont;

int CSSveyaJSMi(void) {
    const char *uzanti = strrchr(aktifDosya, '.');
    if (uzanti) {
        if (_stricmp(uzanti, ".css") == 0 || _stricmp(uzanti, ".js") == 0) {
            return 1;
        }
    }
    return 0;
}

int DosyaSecPenceresi(HWND hwnd, char* yol, int kaydetModu) {
    OPENFILENAMEA ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = yol;
    ofn.nMaxFile = 260;
    ofn.lpstrFilter = "Tum Dosyalar (*.*)\0*.*\0HTML Dosyalari (*.html)\0*.html\0CSS Dosyalari (*.css)\0*.css\0JS Dosyalari (*.js)\0*.js\0C Dosyalari (*.c)\0*.c\0";
    ofn.Flags = kaydetModu ? OFN_OVERWRITEPROMPT : (OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST);

    return kaydetModu ? GetSaveFileNameA(&ofn) : GetOpenFileNameA(&ofn);
}

char* SatirSonuDuzelt(const char* metin) {
    int len = strlen(metin);
    char* yeni = (char*)malloc(len * 2 + 1);
    if (!yeni) return NULL;
    int j = 0;
    for (int i = 0; i < len; i++) {
        if (metin[i] == '\r') {
            yeni[j++] = '\r';
            yeni[j++] = '\n';
            if (metin[i + 1] == '\n') i++; // Zaten \r\n ise çift satır atlamasın
        } 
        else if (metin[i] == '\n') {
            yeni[j++] = '\r';
            yeni[j++] = '\n';
        } 
        else {
            yeni[j++] = metin[i];
        }
    }
    yeni[j] = '\0';
    return yeni;
}



void DosyadanYukle(HWND hwnd, const char* yol) {
    FILE* f = fopen(yol, "rb");
    if (f) {
        fseek(f, 0, SEEK_END);
        long boyut = ftell(f);
        if (boyut < 0) {
            fclose(f);
            return;
        }
        fseek(f, 0, SEEK_SET);
        char* buf = (char*)malloc(boyut + 1);
        if (buf) {
            fread(buf, 1, boyut, f);
            buf[boyut] = '\0';
            char* duzgun = SatirSonuDuzelt(buf);
            if (duzgun) {
                SetWindowTextA(hwnd, duzgun);
                free(duzgun);
            } else {
                SetWindowTextA(hwnd, buf);
            }
            free(buf);
        }
        fclose(f);
    }
}

void SekmeMetniniKaydet(int index) {
    if (index < 0 || index >= sekmeSayisi) return;
    int len = GetWindowTextLengthA(hEdit);
    if (sekmeler[index].icerik) free(sekmeler[index].icerik);
    sekmeler[index].icerik = (char*)malloc(len + 1);
    if (sekmeler[index].icerik) {
        GetWindowTextA(hEdit, sekmeler[index].icerik, len + 1);
    }
}

void SekmeyeGec(HWND hwnd, int yeniIndex) {
    if (yeniIndex < 0 || yeniIndex >= sekmeSayisi) return;
    SekmeMetniniKaydet(aktifSekme);
    aktifSekme = yeniIndex;
    SendMessageA(hTab, TCM_SETCURSEL, aktifSekme, 0);
    SetWindowTextA(hEdit, sekmeler[aktifSekme].icerik ? sekmeler[aktifSekme].icerik : "");
    strcpy(aktifDosya, sekmeler[aktifSekme].yol);
    SetWindowTextA(hwnd, sekmeler[aktifSekme].ad);
}

void YeniSekmeEkle(HWND hwnd, const char* ad, const char* yol, const char* baslangicMetni) {
    if (sekmeSayisi >= MAX_SEKME) {
        MessageBoxA(hwnd, "En fazla 15 sekme acabilirsiniz!", "BirdHtml", MB_OK);
        return;
    }
    if (sekmeSayisi > 0) SekmeMetniniKaydet(aktifSekme);

    const char *dosyaAdi = yol;
    const char *sonEgik = strrchr(yol, '\\');
    if (sonEgik != NULL) {
        dosyaAdi = sonEgik + 1;
    }

    int idx = sekmeSayisi++;
    strncpy(sekmeler[idx].ad, dosyaAdi, sizeof(sekmeler[idx].ad) - 1);
    sekmeler[idx].ad[sizeof(sekmeler[idx].ad) - 1] = '\0';
    strncpy(sekmeler[idx].yol, yol, sizeof(sekmeler[idx].yol) - 1);
    sekmeler[idx].yol[sizeof(sekmeler[idx].yol) - 1] = '\0';
    sekmeler[idx].icerik = strdup(baslangicMetni);

    TCITEMA tie = {0};
    tie.mask = TCIF_TEXT;
    tie.pszText = sekmeler[idx].ad;
    SendMessageA(hTab, TCM_INSERTITEMA, idx, (LPARAM)&tie);

    aktifSekme = idx;
    SendMessageA(hTab, TCM_SETCURSEL, aktifSekme, 0);
    SetWindowTextA(hEdit, sekmeler[aktifSekme].icerik ? sekmeler[aktifSekme].icerik : "");
    strcpy(aktifDosya, sekmeler[aktifSekme].yol);
    SetWindowTextA(hwnd, sekmeler[aktifSekme].ad);
}

void AktifSekmeyiKapat(HWND hwnd) {
    if (sekmeSayisi <= 1) return;

    if (sekmeler[aktifSekme].icerik) {
        free(sekmeler[aktifSekme].icerik);
        sekmeler[aktifSekme].icerik = NULL;
    }

    for (int i = aktifSekme; i < sekmeSayisi - 1; i++) {
        sekmeler[i] = sekmeler[i + 1];
    }
    sekmeSayisi--;

    SendMessageA(hTab, TCM_DELETEITEM, aktifSekme, 0);

    if (aktifSekme >= sekmeSayisi) {
        aktifSekme = sekmeSayisi - 1;
    }

    SendMessageA(hTab, TCM_SETCURSEL, aktifSekme, 0);
    SetWindowTextA(hEdit, sekmeler[aktifSekme].icerik ? sekmeler[aktifSekme].icerik : "");
    strcpy(aktifDosya, sekmeler[aktifSekme].yol);
    SetWindowTextA(hwnd, sekmeler[aktifSekme].ad);
}

WNDPROC wpOrigEditProc;

void AkilliEnter(HWND hwnd) {
    DWORD start, end;
    SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);

    int lineIdx = SendMessage(hwnd, EM_LINEFROMCHAR, start, 0);
    int lineStart = SendMessage(hwnd, EM_LINEINDEX, lineIdx, 0);

    char lineBuf[1024] = {0};
    *(WORD*)lineBuf = sizeof(lineBuf) - 1;
    int copied = SendMessage(hwnd, EM_GETLINE, lineIdx, (LPARAM)lineBuf);
    lineBuf[copied] = '\0';

    char indent[256] = {0};
    int i = 0, j = 0;
    while (lineBuf[i] == ' ' || lineBuf[i] == '\t') {
        if (lineBuf[i] == '\t') {
            strcat(indent, "    ");
            j += 4;
        } else {
            indent[j++] = ' ';
            indent[j] = '\0';
        }
        i++;
    }

    char prevChar = (start > lineStart && (start - lineStart - 1) < copied) ? lineBuf[start - lineStart - 1] : 0;
    if (prevChar == '{' || (prevChar == '>')) {
        strcat(indent, "    ");
    }

    char insertText[300];
    snprintf(insertText, sizeof(insertText), "\r\n%s", indent);
    SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)insertText);
}

void DosyayaKaydet(HWND hwnd, const char* dosyaAdi) {
    int len = GetWindowTextLength(hwnd);
    char* buf = (char*)malloc(len + 1);
    if (buf) {
        GetWindowText(hwnd, buf, len + 1);
        FILE* f = fopen(dosyaAdi, "wb");
        if (f) {
            fwrite(buf, 1, len, f);
            fclose(f);
        }
        free(buf);
    }
}

int KapanmayanEtiketMi(const char* etiket) {
    const char* liste[] = {
        "area", "base", "br", "col", "embed", "hr", "img", 
        "input", "link", "meta", "param", "source", "track", "wbr"
    };
    int toplam = sizeof(liste) / sizeof(liste[0]);

    for (int i = 0; i < toplam; i++) {
        if (_stricmp(etiket, liste[i]) == 0) {
            return 1;
        }
    }
    return 0;
}
int AktifSatiriAl(HWND hwnd, char* satirBuf, int maxBoyut, int* satirIciImlec) {
    DWORD start, end;
    SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
    int satirIdx = SendMessage(hwnd, EM_LINEFROMCHAR, start, 0);
    int satirBaslangic = SendMessage(hwnd, EM_LINEINDEX, satirIdx, 0);

    *(WORD*)satirBuf = maxBoyut - 1;
    int kopyalanan = SendMessage(hwnd, EM_GETLINE, satirIdx, (LPARAM)satirBuf);
    satirBuf[kopyalanan] = '\0';

    *satirIciImlec = (int)(start - satirBaslangic);
    return kopyalanan;
}


LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CHAR) {
        char ch = (char)wParam;
        const char* pair = NULL;

        if (ch == '"') pair = "\"\"";
        else if (ch == '\'') pair = "''";
        else if (ch == '(') pair = "()";
        else if (ch == '{') pair = "{}";
        else if (ch == '[') pair = "[]";

        if (pair != NULL) {
            SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)pair);
            DWORD start, end;
            SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            SendMessage(hwnd, EM_SETSEL, start - 1, start - 1);
            return 0;
        }

        if (ch == '\t') {
            SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)"    ");
            return 0;
        }

        if (ch == '*' && !CSSveyaJSMi()) {
            // opsiyonel, HTML'de normal davranış
        }
        if (ch == '*' && CSSveyaJSMi()) {
            DWORD start, end;
            SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            if (start > 0) {
                char onceki[2] = {0};
                int len = GetWindowTextLength(hwnd);
                char *buf = (char*)malloc(len + 1);
                if (buf) {
                    GetWindowText(hwnd, buf, len + 1);
                    onceki[0] = buf[start - 1];
                    if (onceki[0] == '/') {
                        SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)"*/");
                        DWORD yeni;
                        SendMessage(hwnd, EM_GETSEL, (WPARAM)&yeni, (LPARAM)&end);
                        SendMessage(hwnd, EM_SETSEL, yeni - 2, yeni - 2);
                        free(buf);
                        return 0;
                    }
                    free(buf);
                }
            }
        }

        if (ch == '!') {
            DWORD start, end;
            SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            if (!CSSveyaJSMi() && start >= 6) {
                int len = GetWindowTextLength(hwnd);
                char *buf = (char*)malloc(len + 1);
                if (buf) {
                    GetWindowText(hwnd, buf, len + 1);
                    if (strncmp(buf + start - 6, "htmis!", 6) == 0) {
                        SendMessage(hwnd, EM_SETSEL, start - 6, start);
                        const char *iskelet =
                            "<!DOCTYPE html>\r\n"
                            "<html lang=\"en\">\r\n"
                            "<head>\r\n"
                            "    <meta charset=\"UTF-8\">\r\n"
                            "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\r\n"
                            "    <title>Document</title>\r\n"
                            "    <style>\r\n"
                            "        \r\n"
                            "    </style>\r\n"
                            "</head>\r\n"
                            "<body>\r\n"
                            "    \r\n"
                            "    <script>\r\n"
                            "        \r\n"
                            "    </script>\r\n"
                            "</body>\r\n"
                            "</html>";
                        SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)iskelet);
                        free(buf);
                        return 0;
                    }
                    free(buf);
                }
            }
        }

        if (ch == '\r') {
            AkilliEnter(hwnd);
            return 0;
        }

        if (ch == '>' && !CSSveyaJSMi()) {
            char sat[1024];
            int pos = 0;
            AktifSatiriAl(hwnd, sat, 1024, &pos);

            int sol = pos - 1;
            while (sol >= 0 && sat[sol] != '<' && sat[sol] != '>') {
                sol--;
            }

            if (sol >= 0 && sat[sol] == '<' && sat[sol + 1] != '/' && sat[sol + 1] != '!' && pos > 0 && sat[pos - 1] != '/') {
                char etiket[64] = {0};
                int j = 0;
                int k = sol + 1;
                while (k < pos && sat[k] != ' ' && j < 60) {
                    etiket[j++] = sat[k++];
                }
                etiket[j] = '\0';

                if (j > 0 && !KapanmayanEtiketMi(etiket)) {
                    char kapanis[80];
                    sprintf(kapanis, "></%s>", etiket);
                    SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)kapanis);

                    DWORD yeniPos, end;
                    SendMessage(hwnd, EM_GETSEL, (WPARAM)&yeniPos, (LPARAM)&end);
                    int geriAdim = j + 3;
                    SendMessage(hwnd, EM_SETSEL, yeniPos - geriAdim, yeniPos - geriAdim);
                    return 0;
                }
            }
        }
    }
    else if (msg == WM_PASTE) {
        if (OpenClipboard(hwnd)) {
            HANDLE hData = GetClipboardData(CF_TEXT);
            if (hData) {
                char* panoMetin = (char*)GlobalLock(hData);
                if (panoMetin) {
                    char* duzgun = SatirSonuDuzelt(panoMetin);
                    if (duzgun) {
                        SendMessageA(hwnd, EM_REPLACESEL, TRUE, (LPARAM)duzgun);
                        free(duzgun);
                    }
                    GlobalUnlock(hData);
                }
            }
            CloseClipboard();
        }
        return 0; // Standart yapıştırmayı durdur, bizim düzelttiğimizi yapıştır
    }

    else if (msg == WM_KEYDOWN) {
    	if (wParam == 'A' && (GetKeyState(VK_CONTROL) & 0x8000)) {
        	SendMessage(hwnd, EM_SETSEL, 0, -1);
        	return 0;
    	}
        if (wParam == VK_BACK) {
            DWORD start, end;
            SendMessage(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);

            if (start == end && start > 0) {
                int len = GetWindowTextLength(hwnd);
                char *buf = (char*)malloc(len + 1);
                if (buf) {
                    GetWindowText(hwnd, buf, len + 1);
                    char sol = buf[start - 1];
                    char sag = buf[start];

                    if ((sol == '"' && sag == '"') ||
                        (sol == '\'' && sag == '\'') ||
                        (sol == '(' && sag == ')') ||
                        (sol == '{' && sag == '}') ||
                        (sol == '[' && sag == ']')) {
                        SendMessage(hwnd, EM_SETSEL, start - 1, start + 1);
                        SendMessage(hwnd, EM_REPLACESEL, TRUE, (LPARAM)"");
                        free(buf);
                        return 0;
                    }
                    free(buf);
                }
            }
        }

		if (wParam == VK_F5) {
  		   DosyayaKaydet(hwnd, aktifDosya);
   		   ShellExecuteA(NULL, "open", aktifDosya, NULL, NULL, SW_SHOWNORMAL);
 		   return 0;
		}


        if (wParam == 'S' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            char dosyaYolu[MAX_PATH] = "";
            OPENFILENAMEA ofn = {0};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFile = dosyaYolu;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrFilter = "Tum Dosyalar (*.*)\0*.*\0HTML Dosyalari (*.html)\0*.html\0CSS Dosyalari (*.css)\0*.css\0JS Dosyalari (*.js)\0*.js\0";
            ofn.Flags = OFN_OVERWRITEPROMPT;
            if (GetSaveFileNameA(&ofn)) {
                DosyayaKaydet(hwnd, dosyaYolu);
                strcpy(aktifDosya, dosyaYolu);
                strcpy(sekmeler[aktifSekme].yol, dosyaYolu);
                char *ad = strrchr(dosyaYolu, '\\');
                if (ad) ad++; else ad = dosyaYolu;
                strncpy(sekmeler[aktifSekme].ad, ad, sizeof(sekmeler[aktifSekme].ad) - 1);
                sekmeler[aktifSekme].ad[sizeof(sekmeler[aktifSekme].ad) - 1] = '\0';
                TCITEMA tie = {0};
                tie.mask = TCIF_TEXT;
                tie.pszText = sekmeler[aktifSekme].ad;
                SendMessageA(hTab, TCM_SETITEMA, aktifSekme, (LPARAM)&tie);
                SetWindowTextA(GetParent(hwnd), sekmeler[aktifSekme].ad);
            }
            return 0;
        }

        if (wParam == 'W' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            AktifSekmeyiKapat(GetParent(hwnd));
            return 0;
        }
    }
        LRESULT res = CallWindowProc(wpOrigEditProc, hwnd, msg, wParam, lParam);

    if (msg == WM_KEYUP || msg == WM_MOUSEWHEEL || msg == WM_VSCROLL || msg == WM_CHAR || msg == WM_PASTE || msg == WM_KEYDOWN) {
        RECT solSerit = { 0, 28, 50, 2000 };
        InvalidateRect(GetParent(hwnd), &solSerit, FALSE);
    }

    return res;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HMENU hMenu = CreateMenu();
            HMENU hDosya = CreatePopupMenu();
            AppendMenuA(hDosya, MF_STRING, ID_YENI, "Yeni Sekme / Dosya");
            AppendMenuA(hDosya, MF_STRING, ID_AC, "Dosya Ac...");
            AppendMenuA(hDosya, MF_STRING, ID_KAYDET, "Farkli Kaydet...");
            AppendMenuA(hDosya, MF_STRING, ID_SEKME_KAPAT, "Sekmeyi Kapat");

            HMENU hTarayici = CreatePopupMenu();
            AppendMenuA(hTarayici, MF_STRING, ID_CHROME, "Google Chrome'da Ac");
            AppendMenuA(hTarayici, MF_STRING, ID_EDGE, "Microsoft Edge'de Ac");
            AppendMenuA(hTarayici, MF_STRING, ID_FIREFOX, "Firefox'ta Ac");

            AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hDosya, "Dosya");
            AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hTarayici, "Tarayicida Ac");
            SetMenu(hwnd, hMenu);

            InitCommonControls();
            hTab = CreateWindowExA(0, WC_TABCONTROLA, "", WS_CHILD | WS_VISIBLE | TCS_TABS,
                0, 0, 800, 28, hwnd, (HMENU)ID_TAB, GetModuleHandle(NULL), NULL);

            hEdit = CreateWindowEx(
                0, "EDIT", "",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN,
                50, 28, 750, 572,
                hwnd, (HMENU)ID_EDIT, GetModuleHandle(NULL), NULL
            );
            SendMessage(hEdit, EM_SETLIMITTEXT, 10000000, 0);
            wpOrigEditProc = (WNDPROC)SetWindowLongPtr(hEdit, GWLP_WNDPROC, (LONG_PTR)EditSubclassProc);

            hFont = CreateFontA(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");
            hArkaPlanFircasi = CreateSolidBrush(RGB(30, 30, 30));
            SendMessage(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessage(hTab, WM_SETFONT, (WPARAM)hFont, TRUE);

            YeniSekmeEkle(hwnd, "index.html", "index.html", "");
            SetFocus(hEdit);
            break;
        }
        case WM_PAINT: {
        	PAINTSTRUCT ps;
        	
        	HDC hdc = BeginPaint(hwnd, &ps);
        	RECT rc; GetClientRect(hwnd, &rc);
        	RECT solSerit = { 0, 28, 50, rc.bottom };
        	HBRUSH firca = CreateSolidBrush(RGB(25, 25, 25));
        	
        	FillRect(hdc, &solSerit, firca);
        	DeleteObject(firca);
        	SelectObject(hdc, hFont);
        	SetBkMode(hdc, TRANSPARENT);
        	SetTextColor(hdc, RGB(130, 130, 130));
        	TEXTMETRIC tm; GetTextMetrics(hdc, &tm);
        	
        	int ilkSatir = SendMessage(hEdit, EM_GETFIRSTVISIBLELINE, 0, 0);
        	int toplamSatir = SendMessage(hEdit, EM_GETLINECOUNT, 0, 0);
        	
        	int y = 28;
        	int satir = ilkSatir;
        	
        	while (y < rc.bottom && satir < toplamSatir) {
        		char buf[16];
        		
        		sprintf(buf, "%d", satir + 1);
        		TextOutA(hdc, 10, y, buf, strlen(buf));
        		
        		y += tm.tmHeight;
        		satir++;
			}
			EndPaint(hwnd, &ps);
			break;
		}
        	
        case WM_NOTIFY: {
            LPNMHDR nm = (LPNMHDR)lParam;
            if (nm->idFrom == ID_TAB && nm->code == TCN_SELCHANGE) {
                int secilen = SendMessageA(hTab, TCM_GETCURSEL, 0, 0);
                SekmeyeGec(hwnd, secilen);
            }
            break;
        }
        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case ID_YENI: {
                    char yeniAd[32];
                    sprintf(yeniAd, "index %d.html", sekmeSayisi + 1);
                    YeniSekmeEkle(hwnd, yeniAd, yeniAd, "");
                    break;
                }
                case ID_AC: {
                    char secilenYol[260] = "";
                    if (DosyaSecPenceresi(hwnd, secilenYol, 0)) {
                        char *ad = strrchr(secilenYol, '\\');
                        if (ad) ad++; else ad = secilenYol;
                        YeniSekmeEkle(hwnd, ad, secilenYol, "");
                        DosyadanYukle(hEdit, secilenYol);
                        SekmeMetniniKaydet(aktifSekme);
                    }
                    break;
                }
                case ID_KAYDET: {
                    char secilenYol[260];
                    strcpy(secilenYol, aktifDosya);
                    if (DosyaSecPenceresi(hwnd, secilenYol, 1)) {
                        DosyayaKaydet(hEdit, secilenYol);
                        strcpy(aktifDosya, secilenYol);
                        strcpy(sekmeler[aktifSekme].yol, secilenYol);
                        char *ad = strrchr(secilenYol, '\\');
                        if (ad) ad++; else ad = secilenYol;
                        strncpy(sekmeler[aktifSekme].ad, ad, sizeof(sekmeler[aktifSekme].ad) - 1);
                        sekmeler[aktifSekme].ad[sizeof(sekmeler[aktifSekme].ad) - 1] = '\0';
                        TCITEMA tie = {0};
                        tie.mask = TCIF_TEXT;
                        tie.pszText = sekmeler[aktifSekme].ad;
                        SendMessageA(hTab, TCM_SETITEMA, aktifSekme, (LPARAM)&tie);
                        SetWindowTextA(hwnd, sekmeler[aktifSekme].ad);
                    }
                    break;
                }
		case ID_CHROME:
  		  	DosyayaKaydet(hEdit, aktifDosya);
    		ShellExecuteA(NULL, "open", "chrome.exe", aktifDosya, NULL, SW_SHOWNORMAL);
    		break;
		case ID_EDGE:
    		DosyayaKaydet(hEdit, aktifDosya);
    		ShellExecuteA(NULL, "open", "msedge.exe", aktifDosya, NULL, SW_SHOWNORMAL);
    		break;
		case ID_FIREFOX:
    		DosyayaKaydet(hEdit, aktifDosya);
    		ShellExecuteA(NULL, "open", "firefox.exe", aktifDosya, NULL, SW_SHOWNORMAL);
    		break;
    	case ID_SEKME_KAPAT:
    		AktifSekmeyiKapat(hwnd);
    		break;
    }
   	break;
}
        case WM_SIZE:
            MoveWindow(hTab, 0, 0, LOWORD(lParam), 28, TRUE);
            MoveWindow(hEdit, 50, 28, LOWORD(lParam) - 50, HIWORD(lParam) - 28, TRUE);
            break;
        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, RGB(230, 230, 230));
            SetBkColor(hdc, RGB(30, 30, 30));
            return (LRESULT)hArkaPlanFircasi;
        }
        case WM_DESTROY: {
            for (int i = 0; i < sekmeSayisi; i++) {
                if (sekmeler[i].icerik) {
                    free(sekmeler[i].icerik);
                    sekmeler[i].icerik = NULL;
                }
            }
            if (hArkaPlanFircasi) DeleteObject(hArkaPlanFircasi);
            PostQuitMessage(0);
            break;
        }
        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int main() {
    HINSTANCE hInstance = GetModuleHandle(NULL);
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "BirdHtmlClass";
    wc.hCursor = LoadCursor(NULL, IDC_IBEAM);

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0, "BirdHtmlClass", "BirdHtml v0.3 - [F5: Tarayicida Ac | Ctrl+S: Kaydet]",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 900, 650,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
