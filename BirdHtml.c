#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>


#define ID_TAB 102
#define MAX_SEKME 15

typedef struct {
    wchar_t ad[64];
    wchar_t yol[260];
    wchar_t *icerik;
} Sekme;

Sekme sekmeler[MAX_SEKME];
int sekmeSayisi = 0;
int aktifSekme = 0;
HBRUSH hArkaPlanFircasi = NULL;
HWND hTab;

#define ID_EDIT         101
#define ID_YENI         201
#define ID_AC           202
#define ID_KAYDET       203
#define ID_SEKME_KAPAT  204
#define ID_CHROME       301
#define ID_EDGE         302
#define ID_FIREFOX      303

// Global'lere oncelik
wchar_t aktifDosya[260] = L"index.html";
HWND hEdit;
HFONT hFont;

int CSSveyaJSMi(void) {
    const wchar_t *uzanti = wcsrchr(aktifDosya, L'.');
    if (uzanti) {
        if (_wcsicmp(uzanti, L".css") == 0 || _wcsicmp(uzanti, L".js") == 0) {
            return 1;
        }
    }
    return 0;
}

int DosyaSecPenceresi(HWND hwnd, wchar_t* yol, int kaydetModu) {
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = yol;
    ofn.nMaxFile = 260;
    ofn.lpstrFilter = L"Tum Dosyalar (*.*)\0*.*\0HTML Dosyalari (*.html)\0*.html\0CSS Dosyalari (*.css)\0*.css\0JS Dosyalari (*.js)\0*.js\0C Dosyalari (*.c)\0*.c\0";
    ofn.Flags = kaydetModu ? OFN_OVERWRITEPROMPT : (OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST);

    return kaydetModu ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
}

wchar_t* SatirSonuDuzelt(const wchar_t* metin) {
    int len = wcslen(metin);
    wchar_t* yeni = (wchar_t*)malloc((len * 2 + 1) * sizeof(wchar_t));
    if (!yeni) return NULL;
    int j = 0;
    for (int i = 0; i < len; i++) {
        if (metin[i] == L'\r') {
            yeni[j++] = L'\r';
            yeni[j++] = L'\n';
            if (metin[i + 1] == L'\n') i++; // Zaten \r\n ise cift satir atlamasin
        }
        else if (metin[i] == L'\n') {
            yeni[j++] = L'\r';
            yeni[j++] = L'\n';
        }
        else {
            yeni[j++] = metin[i];
        }
    }
    yeni[j] = L'\0';
    return yeni;
}

void DosyadanYukle(HWND hwnd, const wchar_t* yol) {
    FILE* f = _wfopen(yol, L"rb");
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
            int wlen = MultiByteToWideChar(CP_UTF8, 0, buf, -1, NULL, 0);
            if (wlen > 0) {
                wchar_t* wbuf = (wchar_t*)malloc(wlen * sizeof(wchar_t));
                if (wbuf) {
                    MultiByteToWideChar(CP_UTF8, 0, buf, -1, wbuf, wlen);
                    wchar_t* duzgun = SatirSonuDuzelt(wbuf);
                    if (duzgun) {
                        SetWindowTextW(hwnd, duzgun);
                        free(duzgun);
                    } else {
                        SetWindowTextW(hwnd, wbuf);
                    }
                    free(wbuf);
                }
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
    sekmeler[index].icerik = (wchar_t*)malloc((len + 1) * sizeof(wchar_t));
    if (sekmeler[index].icerik) {
        GetWindowTextW(hEdit, sekmeler[index].icerik, len + 1);
    }
}

void SekmeyeGec(HWND hwnd, int yeniIndex) {
    if (yeniIndex < 0 || yeniIndex >= sekmeSayisi) return;
    SekmeMetniniKaydet(aktifSekme);
    aktifSekme = yeniIndex;
    SendMessageW(hTab, TCM_SETCURSEL, aktifSekme, 0);
    SetWindowTextW(hEdit, sekmeler[aktifSekme].icerik ? sekmeler[aktifSekme].icerik : L"");
    wcscpy(aktifDosya, sekmeler[aktifSekme].yol);
    SetWindowTextW(hwnd, sekmeler[aktifSekme].ad);
}

void YeniSekmeEkle(HWND hwnd, const wchar_t* ad, const wchar_t* yol, const wchar_t* baslangicMetni) {
    if (sekmeSayisi >= MAX_SEKME) {
        MessageBoxW(hwnd, L"En fazla 15 sekme acabilirsiniz!", L"BirdHtml", MB_OK);
        return;
    }
    if (sekmeSayisi > 0) SekmeMetniniKaydet(aktifSekme);

    const wchar_t *dosyaAdi = yol;
    const wchar_t *sonEgik = wcsrchr(yol, L'\\');
    if (sonEgik != NULL) {
        dosyaAdi = sonEgik + 1;
    }

    int idx = sekmeSayisi++;
    wcsncpy(sekmeler[idx].ad, dosyaAdi, sizeof(sekmeler[idx].ad)/sizeof(wchar_t) - 1);
    sekmeler[idx].ad[sizeof(sekmeler[idx].ad)/sizeof(wchar_t) - 1] = L'\0';
    wcsncpy(sekmeler[idx].yol, yol, sizeof(sekmeler[idx].yol)/sizeof(wchar_t) - 1);
    sekmeler[idx].yol[sizeof(sekmeler[idx].yol)/sizeof(wchar_t) - 1] = L'\0';
    sekmeler[idx].icerik = _wcsdup(baslangicMetni);

    TCITEMW tie = {0};
    tie.mask = TCIF_TEXT;
    tie.pszText = sekmeler[idx].ad;
    SendMessageW(hTab, TCM_INSERTITEMW, idx, (LPARAM)&tie);

    aktifSekme = idx;
    SendMessageW(hTab, TCM_SETCURSEL, aktifSekme, 0);
    SetWindowTextW(hEdit, sekmeler[aktifSekme].icerik ? sekmeler[aktifSekme].icerik : L"");
    wcscpy(aktifDosya, sekmeler[aktifSekme].yol);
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
    SetWindowTextW(hEdit, sekmeler[aktifSekme].icerik ? sekmeler[aktifSekme].icerik : L"");
    wcscpy(aktifDosya, sekmeler[aktifSekme].yol);
    SetWindowTextW(hwnd, sekmeler[aktifSekme].ad);
}

WNDPROC wpOrigEditProc;

void AkilliEnter(HWND hwnd) {
    DWORD start, end;
    SendMessageW(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);

    int lineIdx = SendMessageW(hwnd, EM_LINEFROMCHAR, start, 0);
    int lineStart = SendMessageW(hwnd, EM_LINEINDEX, lineIdx, 0);

    wchar_t lineBuf[1024] = {0};
    *(WORD*)lineBuf = sizeof(lineBuf)/sizeof(wchar_t) - 1;
    int copied = SendMessageW(hwnd, EM_GETLINE, lineIdx, (LPARAM)lineBuf);
    lineBuf[copied] = L'\0';

    wchar_t indent[256] = {0};
    int i = 0, j = 0;
    while (lineBuf[i] == L' ' || lineBuf[i] == L'\t') {
        if (lineBuf[i] == L'\t') {
            wcscat(indent, L"    ");
            j += 4;
        } else {
            indent[j++] = L' ';
            indent[j] = L'\0';
        }
        i++;
    }

    wchar_t prevChar = (start > (DWORD)lineStart && (start - lineStart - 1) < (DWORD)copied) ? lineBuf[start - lineStart - 1] : 0;
    if (prevChar == L'{' || (prevChar == L'>')) {
        wcscat(indent, L"    ");
    }

    wchar_t insertText[300];
    swprintf(insertText, 300, L"\r\n%ls", indent);
    SendMessageW(hwnd, EM_REPLACESEL, TRUE, (LPARAM)insertText);
}

void DosyayaKaydet(HWND hwnd, const wchar_t* dosyaAdi) {
    int len = GetWindowTextLengthW(hwnd);
    wchar_t* wbuf = (wchar_t*)malloc((len + 1) * sizeof(wchar_t));
    if (wbuf) {
        GetWindowTextW(hwnd, wbuf, len + 1);
        int utf8len = WideCharToMultiByte(CP_UTF8, 0, wbuf, -1, NULL, 0, NULL, NULL);
        if (utf8len > 0) {
            char* utf8buf = (char*)malloc(utf8len);
            if (utf8buf) {
                WideCharToMultiByte(CP_UTF8, 0, wbuf, -1, utf8buf, utf8len, NULL, NULL);
                FILE* f = _wfopen(dosyaAdi, L"wb");
                if (f) {
                    fwrite(utf8buf, 1, utf8len - 1, f);
                    fclose(f);
                }
                free(utf8buf);
            }
        }
        free(wbuf);
    }
}

int KapanmayanEtiketMi(const wchar_t* etiket) {
    const wchar_t* liste[] = {
        L"area", L"base", L"br", L"col", L"embed", L"hr", L"img",
        L"input", L"link", L"meta", L"param", L"source", L"track", L"wbr"
    };
    int toplam = sizeof(liste) / sizeof(liste[0]);

    for (int i = 0; i < toplam; i++) {
        if (_wcsicmp(etiket, liste[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

int AktifSatiriAl(HWND hwnd, wchar_t* satirBuf, int maxBoyut, int* satirIciImlec) {
    DWORD start, end;
    SendMessageW(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
    int satirIdx = SendMessageW(hwnd, EM_LINEFROMCHAR, start, 0);
    int satirBaslangic = SendMessageW(hwnd, EM_LINEINDEX, satirIdx, 0);

    *(WORD*)satirBuf = maxBoyut - 1;
    int kopyalanan = SendMessageW(hwnd, EM_GETLINE, satirIdx, (LPARAM)satirBuf);
    satirBuf[kopyalanan] = L'\0';

    *satirIciImlec = (int)(start - satirBaslangic);
    return kopyalanan;
}

LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CHAR) {
        wchar_t ch = (wchar_t)wParam;
        const wchar_t* pair = NULL;

        if (ch == L'"') pair = L"\"\"";
        else if (ch == L'\'') pair = L"''";
        else if (ch == L'(') pair = L"()";
        else if (ch == L'{') pair = L"{}";
        else if (ch == L'[') pair = L"[]";

        if (pair != NULL) {
            SendMessageW(hwnd, EM_REPLACESEL, TRUE, (LPARAM)pair);
            DWORD start, end;
            SendMessageW(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            SendMessageW(hwnd, EM_SETSEL, start - 1, start - 1);
            return 0;
        }

        if (ch == L'\t') {
            SendMessageW(hwnd, EM_REPLACESEL, TRUE, (LPARAM)L"    ");
            return 0;
        }

        if (ch == L'*' && !CSSveyaJSMi()) {
            // opsiyonel, HTML'de normal davranis
        }
        if (ch == L'*' && CSSveyaJSMi()) {
            DWORD start, end;
            SendMessageW(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            if (start > 0) {
                wchar_t onceki[2] = {0};
                int len = GetWindowTextLengthW(hwnd);
                wchar_t *buf = (wchar_t*)malloc((len + 1) * sizeof(wchar_t));
                if (buf) {
                    GetWindowTextW(hwnd, buf, len + 1);
                    onceki[0] = buf[start - 1];
                    if (onceki[0] == L'/') {
                        SendMessageW(hwnd, EM_REPLACESEL, TRUE, (LPARAM)L"*/");
                        DWORD yeni;
                        SendMessageW(hwnd, EM_GETSEL, (WPARAM)&yeni, (LPARAM)&end);
                        SendMessageW(hwnd, EM_SETSEL, yeni - 2, yeni - 2);
                        free(buf);
                        return 0;
                    }
                    free(buf);
                }
            }
        }

        if (ch == L'!') {
            DWORD start, end;
            SendMessageW(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            if (!CSSveyaJSMi() && start >= 6) {
                int len = GetWindowTextLengthW(hwnd);
                wchar_t *buf = (wchar_t*)malloc((len + 1) * sizeof(wchar_t));
                if (buf) {
                    GetWindowTextW(hwnd, buf, len + 1);
                    if (wcsncmp(buf + start - 6, L"htmis!", 6) == 0) {
                        SendMessageW(hwnd, EM_SETSEL, start - 6, start);
                        const wchar_t *iskelet =
                            L"<!DOCTYPE html>\r\n"
                            L"<html lang=\"en\">\r\n"
                            L"<head>\r\n"
                            L"    <meta charset=\"UTF-8\">\r\n"
                            L"    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\r\n"
                            L"    <title>Document</title>\r\n"
                            L"    <style>\r\n"
                            L"        \r\n"
                            L"    </style>\r\n"
                            L"</head>\r\n"
                            L"<body>\r\n"
                            L"    \r\n"
                            L"    <script>\r\n"
                            L"        \r\n"
                            L"    </script>\r\n"
                            L"</body>\r\n"
                            L"</html>";
                        SendMessageW(hwnd, EM_REPLACESEL, TRUE, (LPARAM)iskelet);
                        free(buf);
                        return 0;
                    }
                    free(buf);
                }
            }
        }

        if (ch == L'\r') {
            AkilliEnter(hwnd);
            return 0;
        }

        if (ch == L'>' && !CSSveyaJSMi()) {
            wchar_t sat[1024];
            int pos = 0;
            AktifSatiriAl(hwnd, sat, 1024, &pos);

            int sol = pos - 1;
            while (sol >= 0 && sat[sol] != L'<' && sat[sol] != L'>') {
                sol--;
            }

            if (sol >= 0 && sat[sol] == L'<' && sat[sol + 1] != L'/' && sat[sol + 1] != L'!' && pos > 0 && sat[pos - 1] != L'/') {
                wchar_t etiket[64] = {0};
                int j = 0;
                int k = sol + 1;
                while (k < pos && sat[k] != L' ' && j < 60) {
                    etiket[j++] = sat[k++];
                }
                etiket[j] = L'\0';

                if (j > 0 && !KapanmayanEtiketMi(etiket)) {
                    wchar_t kapanis[80];
                    swprintf(kapanis, 80, L"></%ls>", etiket);
                    SendMessageW(hwnd, EM_REPLACESEL, TRUE, (LPARAM)kapanis);

                    DWORD yeniPos, end;
                    SendMessageW(hwnd, EM_GETSEL, (WPARAM)&yeniPos, (LPARAM)&end);
                    int geriAdim = j + 3;
                    SendMessageW(hwnd, EM_SETSEL, yeniPos - geriAdim, yeniPos - geriAdim);
                    return 0;
                }
            }
        }
    }
    else if (msg == WM_PASTE) {
        if (OpenClipboard(hwnd)) {
            HANDLE hData = GetClipboardData(CF_UNICODETEXT);
            if (hData) {
                wchar_t* panoMetin = (wchar_t*)GlobalLock(hData);
                if (panoMetin) {
                    wchar_t* duzgun = SatirSonuDuzelt(panoMetin);
                    if (duzgun) {
                        SendMessageW(hwnd, EM_REPLACESEL, TRUE, (LPARAM)duzgun);
                        free(duzgun);
                    }
                    GlobalUnlock(hData);
                }
            }
            CloseClipboard();
        }
        return 0; // Standart yapistirmayi durdur, bizim duzelttigimizi yapistir
    }

    else if (msg == WM_KEYDOWN) {
        if (wParam == 'A' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            SendMessageW(hwnd, EM_SETSEL, 0, -1);
            return 0;
        }
        if (wParam == VK_BACK) {
            DWORD start, end;
            SendMessageW(hwnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);

            if (start == end && start > 0) {
                int len = GetWindowTextLengthW(hwnd);
                wchar_t *buf = (wchar_t*)malloc((len + 1) * sizeof(wchar_t));
                if (buf) {
                    GetWindowTextW(hwnd, buf, len + 1);
                    wchar_t sol = buf[start - 1];
                    wchar_t sag = buf[start];

                    if ((sol == L'"' && sag == L'"') ||
                        (sol == L'\'' && sag == L'\'') ||
                        (sol == L'(' && sag == L')') ||
                        (sol == L'{' && sag == L'}') ||
                        (sol == L'[' && sag == L']')) {
                        SendMessageW(hwnd, EM_SETSEL, start - 1, start + 1);
                        SendMessageW(hwnd, EM_REPLACESEL, TRUE, (LPARAM)L"");
                        free(buf);
                        return 0;
                    }
                    free(buf);
                }
            }
        }

        if (wParam == VK_F5) {
            DosyayaKaydet(hwnd, aktifDosya);
            ShellExecuteW(NULL, L"open", aktifDosya, NULL, NULL, SW_SHOWNORMAL);
            return 0;
        }

        if (wParam == 'S' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            wchar_t dosyaYolu[MAX_PATH] = L"";
            OPENFILENAMEW ofn = {0};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFile = dosyaYolu;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrFilter = L"Tum Dosyalar (*.*)\0*.*\0HTML Dosyalari (*.html)\0*.html\0CSS Dosyalari (*.css)\0*.css\0JS Dosyalari (*.js)\0*.js\0";
            ofn.Flags = OFN_OVERWRITEPROMPT;
            if (GetSaveFileNameW(&ofn)) {
                DosyayaKaydet(hwnd, dosyaYolu);
                wcscpy(aktifDosya, dosyaYolu);
                wcscpy(sekmeler[aktifSekme].yol, dosyaYolu);
                wchar_t *ad = wcsrchr(dosyaYolu, L'\\');
                if (ad) ad++; else ad = dosyaYolu;
                wcsncpy(sekmeler[aktifSekme].ad, ad, sizeof(sekmeler[aktifSekme].ad)/sizeof(wchar_t) - 1);
                sekmeler[aktifSekme].ad[sizeof(sekmeler[aktifSekme].ad)/sizeof(wchar_t) - 1] = L'\0';
                TCITEMW tie = {0};
                tie.mask = TCIF_TEXT;
                tie.pszText = sekmeler[aktifSekme].ad;
                SendMessageW(hTab, TCM_SETITEMW, aktifSekme, (LPARAM)&tie);
                SetWindowTextW(GetParent(hwnd), sekmeler[aktifSekme].ad);
            }
            return 0;
        }

        if (wParam == 'W' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            AktifSekmeyiKapat(GetParent(hwnd));
            return 0;
        }
    }

    LRESULT res = CallWindowProcW(wpOrigEditProc, hwnd, msg, wParam, lParam);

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
            AppendMenuW(hDosya, MF_STRING, ID_YENI, L"Yeni Sekme / Dosya");
            AppendMenuW(hDosya, MF_STRING, ID_AC, L"Dosya Ac...");
            AppendMenuW(hDosya, MF_STRING, ID_KAYDET, L"Farkli Kaydet...");
            AppendMenuW(hDosya, MF_STRING, ID_SEKME_KAPAT, L"Sekmeyi Kapat");

            HMENU hTarayici = CreatePopupMenu();
            AppendMenuW(hTarayici, MF_STRING, ID_CHROME, L"Google Chrome'da Ac");
            AppendMenuW(hTarayici, MF_STRING, ID_EDGE, L"Microsoft Edge'de Ac");
            AppendMenuW(hTarayici, MF_STRING, ID_FIREFOX, L"Firefox'ta Ac");

            AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hDosya, L"Dosya");
            AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hTarayici, L"Tarayicida Ac");
            SetMenu(hwnd, hMenu);

            InitCommonControls();
            hTab = CreateWindowExW(0, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | TCS_TABS,
                0, 0, 800, 28, hwnd, (HMENU)ID_TAB, GetModuleHandle(NULL), NULL);

            hEdit = CreateWindowExW(
                0, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN,
                50, 28, 750, 572,
                hwnd, (HMENU)ID_EDIT, GetModuleHandle(NULL), NULL
            );
            SendMessageW(hEdit, EM_SETLIMITTEXT, 10000000, 0);
            wpOrigEditProc = (WNDPROC)SetWindowLongPtrW(hEdit, GWLP_WNDPROC, (LONG_PTR)EditSubclassProc);

            hFont = CreateFontW(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
            hArkaPlanFircasi = CreateSolidBrush(RGB(30, 30, 30));
            SendMessageW(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(hTab, WM_SETFONT, (WPARAM)hFont, TRUE);

            YeniSekmeEkle(hwnd, L"index.html", L"index.html", L"");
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
            TEXTMETRICW tm; GetTextMetricsW(hdc, &tm);

            int ilkSatir = SendMessageW(hEdit, EM_GETFIRSTVISIBLELINE, 0, 0);
            int toplamSatir = SendMessageW(hEdit, EM_GETLINECOUNT, 0, 0);

            int y = 28;
            int satir = ilkSatir;

            while (y < rc.bottom && satir < toplamSatir) {
                wchar_t buf[16];

                swprintf(buf, 16, L"%d", satir + 1);
                TextOutW(hdc, 10, y, buf, wcslen(buf));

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
                    wchar_t yeniAd[32];
                    swprintf(yeniAd, 32, L"index %d.html", sekmeSayisi + 1);
                    YeniSekmeEkle(hwnd, yeniAd, yeniAd, L"");
                    break;
                }
                case ID_AC: {
                    wchar_t secilenYol[260] = L"";
                    if (DosyaSecPenceresi(hwnd, secilenYol, 0)) {
                        wchar_t *ad = wcsrchr(secilenYol, L'\\');
                        if (ad) ad++; else ad = secilenYol;
                        YeniSekmeEkle(hwnd, ad, secilenYol, L"");
                        DosyadanYukle(hEdit, secilenYol);
                        SekmeMetniniKaydet(aktifSekme);
                    }
                    break;
                }
                case ID_KAYDET: {
                    wchar_t secilenYol[260];
                    wcscpy(secilenYol, aktifDosya);
                    if (DosyaSecPenceresi(hwnd, secilenYol, 1)) {
                        DosyayaKaydet(hEdit, secilenYol);
                        wcscpy(aktifDosya, secilenYol);
                        wcscpy(sekmeler[aktifSekme].yol, secilenYol);
                        wchar_t *ad = wcsrchr(secilenYol, L'\\');
                        if (ad) ad++; else ad = secilenYol;
                        wcsncpy(sekmeler[aktifSekme].ad, ad, sizeof(sekmeler[aktifSekme].ad)/sizeof(wchar_t) - 1);
                        sekmeler[aktifSekme].ad[sizeof(sekmeler[aktifSekme].ad)/sizeof(wchar_t) - 1] = L'\0';
                        TCITEMW tie = {0};
                        tie.mask = TCIF_TEXT;
                        tie.pszText = sekmeler[aktifSekme].ad;
                        SendMessageW(hTab, TCM_SETITEMW, aktifSekme, (LPARAM)&tie);
                        SetWindowTextW(hwnd, sekmeler[aktifSekme].ad);
                    }
                    break;
                }
                case ID_CHROME:
                    DosyayaKaydet(hEdit, aktifDosya);
                    ShellExecuteW(NULL, L"open", L"chrome.exe", aktifDosya, NULL, SW_SHOWNORMAL);
                    break;
                case ID_EDGE:
                    DosyayaKaydet(hEdit, aktifDosya);
                    ShellExecuteW(NULL, L"open", L"msedge.exe", aktifDosya, NULL, SW_SHOWNORMAL);
                    break;
                case ID_FIREFOX:
                    DosyayaKaydet(hEdit, aktifDosya);
                    ShellExecuteW(NULL, L"open", L"firefox.exe", aktifDosya, NULL, SW_SHOWNORMAL);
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
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int main() {
    HINSTANCE hInstance = GetModuleHandle(NULL);
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"BirdHtmlClass";
    wc.hCursor = LoadCursor(NULL, IDC_IBEAM);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0, L"BirdHtmlClass", L"BirdHtml v0.3 - [F5: Tarayicida Ac | Ctrl+S: Kaydet]",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 900, 650,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}