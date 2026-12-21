#define TAM_UNIT_TEST 1
#include "../src/taskbar-app-memory-win10.wh.cpp"

#include <iostream>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

template <typename A, typename B>
void AssertEquals(const A& actual,
                  const B& expected,
                  const char* testName,
                  const char* file,
                  int line,
                  const char* expr) {
    if (!(actual == expected)) {
        ++g_failures;
        std::cerr << "FAIL [" << testName << "] in " << file << ":" << line
                  << " (" << expr << ")\n";
    }
}

#define ASSERT_EQUALS(actual, expected) \
    AssertEquals((actual), (expected), __func__, __FILE__, __LINE__, #actual " == " #expected)

void TestPinnedLandmarksAndReopenBetween() {
    std::vector<tam::OrderEntry> order = {
        {100, 1, true, L"microsoft.windows.explorer", L""},
        {100, 2, false, L"notepad++.exe", L"notes.txt"},
        {100, 3, true, L"msedge", L""},
    };
    std::vector<tam::VisibleButton> visible = {
        {1, true, L"microsoft.windows.explorer", L""},
        {3, true, L"msedge", L""},
    };
    tam::VisibleButton reopened{22, false, L"notepad++.exe", L"notes.txt"};
    int idx = tam::ComputeInsertIndex(order, visible, reopened, 101);
    ASSERT_EQUALS(idx, 1);
}

void TestMultipleExplorerWindowsScrambledReopen() {
    std::vector<tam::OrderEntry> order = {
        {100, 10, false, L"microsoft.windows.explorer", L"Dropbox"},
        {100, 11, false, L"microsoft.windows.explorer", L"Downloads"},
        {100, 12, false, L"microsoft.windows.explorer", L"Temp"},
    };
    // Suppose Temp opened first, then Dropbox opens -> should go at 0 (before Temp)
    std::vector<tam::VisibleButton> vis1 = {
        {202, false, L"microsoft.windows.explorer", L"Temp"},
    };
    tam::VisibleButton dropbox{200, false, L"microsoft.windows.explorer", L"Dropbox"};
    ASSERT_EQUALS(tam::ComputeInsertIndex(order, vis1, dropbox, 101), 0);

    // Now Dropbox and Temp are visible; Downloads opens -> should go at 1 (between Dropbox and Temp)
    std::vector<tam::VisibleButton> vis2 = {
        {200, false, L"microsoft.windows.explorer", L"Dropbox"},
        {202, false, L"microsoft.windows.explorer", L"Temp"},
    };
    tam::VisibleButton downloads{201, false, L"microsoft.windows.explorer", L"Downloads"};
    ASSERT_EQUALS(tam::ComputeInsertIndex(order, vis2, downloads, 101), 1);
}

void TestExplorerRestartSameBootIdIdenticalTitles() {
    // Two Explorer windows with identical title, differentiated by HWND within same bootId=500
    std::vector<tam::OrderEntry> order = {
        {500, 0x1111, false, L"microsoft.windows.explorer", L"Documents"},
        {500, 0x2222, false, L"notepad.exe", L"todo.txt"},
        {500, 0x3333, false, L"microsoft.windows.explorer", L"Documents"},
    };
    std::vector<tam::VisibleButton> visible = {
        {0x1111, false, L"microsoft.windows.explorer", L"Documents"},
        {0x2222, false, L"notepad.exe", L"todo.txt"},
    };
    tam::VisibleButton secondDocs{0x3333, false, L"microsoft.windows.explorer", L"Documents"};
    ASSERT_EQUALS(tam::ComputeInsertIndex(order, visible, secondDocs, 500), 2);
}

void TestTitleChangedFallbackToAppId() {
    std::vector<tam::OrderEntry> order = {
        {100, 1, true, L"explorer", L""},
        {100, 2, false, L"sublime_text.exe", L"old_file.cpp"},
        {100, 3, true, L"msedge", L""},
    };
    std::vector<tam::VisibleButton> visible = {
        {1, true, L"explorer", L""},
        {3, true, L"msedge", L""},
    };
    tam::VisibleButton sublimeNewFile{99, false, L"sublime_text.exe", L"new_file.py"};
    ASSERT_EQUALS(tam::ComputeInsertIndex(order, visible, sublimeNewFile, 101), 1);
}

void TestMergeVisiblePreservesClosedNeighbors() {
    std::vector<tam::OrderEntry> prev = {
        {100, 1, true, L"pin1", L""},
        {100, 2, false, L"closed_app", L"Hidden"},
        {100, 3, false, L"app_a", L"A"},
        {100, 4, false, L"app_b", L"B"},
    };
    // User dragged app_b before app_a while closed_app was closed
    std::vector<tam::VisibleButton> visible = {
        {1, true, L"pin1", L""},
        {4, false, L"app_b", L"B"},
        {3, false, L"app_a", L"A"},
    };
    auto merged = tam::MergeVisibleIntoOrder(prev, visible, 100);
    ASSERT_EQUALS(merged.size(), static_cast<size_t>(4));
    ASSERT_EQUALS(merged[0].appId, std::wstring(L"pin1"));
    ASSERT_EQUALS(merged[1].appId, std::wstring(L"app_b"));
    ASSERT_EQUALS(merged[2].appId, std::wstring(L"closed_app"));
    ASSERT_EQUALS(merged[3].appId, std::wstring(L"app_a"));
}

void TestTsvRoundTripWithSpecialChars() {
    std::vector<tam::OrderEntry> orig = {
        {12345, 999, true, L"App\\One", L"Tab\tTitle\nLine2"},
        {12345, 1000, false, L"explorer", L"C:\\Temp\\Folder"},
    };
    std::wstring tsv = tam::SerializeOrderTsv(orig);
    auto parsed = tam::DeserializeOrderTsv(tsv);
    ASSERT_EQUALS(parsed.size(), orig.size());
    ASSERT_EQUALS(parsed[0].bootId, orig[0].bootId);
    ASSERT_EQUALS(parsed[0].hwnd, orig[0].hwnd);
    ASSERT_EQUALS(parsed[0].isPinned, orig[0].isPinned);
    ASSERT_EQUALS(parsed[0].appId, orig[0].appId);
    ASSERT_EQUALS(parsed[0].title, orig[0].title);
    ASSERT_EQUALS(parsed[1].title, orig[1].title);
}

void TestMultiWindowDynamicBrowserTitles() {
    const std::wstring edge = L"msedge.userdata.profile1";
    std::vector<tam::OrderEntry> order = {
        {100, 1, false, edge, L"Inbox (3) - user@gmail.com - Gmail - Personal 2 - Microsoft Edge"},
        {100, 2, false, L"electron.app.obsidian", L"o1 - Obsidian 1.15.1"},
        {100, 3, false, edge, L"(2) WhatsApp - Personal 2 - Microsoft Edge"},
        {100, 4, false, edge, L"Google Gemini - Personal 2 - Microsoft Edge"},
    };
    // Suppose Obsidian and Gemini are already open; Gmail and WhatsApp reopen with changed titles
    std::vector<tam::VisibleButton> vis = {
        {20, false, L"electron.app.obsidian", L"Daily Note - o1 - Obsidian 1.15.1"},
        {40, false, edge, L"Google Gemini - Personal 2 - Microsoft Edge"},
    };
    tam::VisibleButton gmailChanged{
        10, false, edge, L"Re: Project Update - user@gmail.com - Gmail - Personal 2 - Microsoft Edge"};
    ASSERT_EQUALS(tam::ComputeInsertIndex(order, vis, gmailChanged, 101), 0);

    tam::VisibleButton whatsappChanged{
        30, false, edge, L"(15) WhatsApp - Personal 2 - Microsoft Edge"};
    ASSERT_EQUALS(tam::ComputeInsertIndex(order, vis, whatsappChanged, 101), 1);
}

void TestSingleWindowVolatileTitles() {
    std::vector<tam::OrderEntry> order = {
        {100, 1, true, L"explorer", L""},
        {100, 2, false, L"sublime_text.exe", L"untitled \u2022 - Sublime Text (UNREGISTERED)"},
        {100, 3, false, L"microsoft.windowsterminal", L"PowerShell"},
    };
    std::vector<tam::VisibleButton> vis = {
        {1, true, L"explorer", L""},
        {30, false, L"microsoft.windowsterminal", L"Administrator: Windows PowerShell"},
    };
    tam::VisibleButton sublimeReopened{20, false, L"sublime_text.exe", L"main.cpp - Sublime Text"};
    ASSERT_EQUALS(tam::ComputeInsertIndex(order, vis, sublimeReopened, 101), 1);
}

void TestNewMultiWindowAppOpensAtEnd() {
    const std::wstring edge = L"MSEdge.UserData.Profile1";
    std::vector<tam::OrderEntry> order = {
        {100, 1, false, edge, L"[z] Gmail and 1 more page - Personal 2 - Microsoft Edge"},
        {100, 2, false, edge, L"WhatsApp - Personal 2 - Microsoft Edge"},
        {100, 3, false, edge, L"[z] Google Gemini and 1 more page - Personal 2 - Microsoft Edge"},
        {100, 4, false, L"Microsoft.AutoGenerated.{TASKMGR}", L"Task Manager"},
        {100, 5, false, edge, L"Muse and 2 more pages - Personal 2 - Microsoft Edge"},
        {100, 0, true, edge, L""},
    };
    std::vector<tam::VisibleButton> vis = {
        {1, false, edge, L"[z] Gmail and 1 more page - Personal 2 - Microsoft Edge"},
        {2, false, edge, L"WhatsApp - Personal 2 - Microsoft Edge"},
        {3, false, edge, L"[z] Google Gemini and 1 more page - Personal 2 - Microsoft Edge"},
        {4, false, L"Microsoft.AutoGenerated.{TASKMGR}", L"Task Manager"},
    };
    // Brand-new Edge window must NOT hijack Muse's closed slot or the pinned Edge slot
    tam::VisibleButton brandNewEdge{
        99, false, edge, L"l.meta.ai/?u=abc - Personal 2 - Microsoft Edge"};
    ASSERT_EQUALS(tam::ComputeInsertIndex(order, vis, brandNewEdge, 100), INT_MAX);

    // Even when a known Edge window is missing, a genuinely new Edge window with
    // no matching title segment must still open on the far right
    std::vector<tam::VisibleButton> visWithoutGmail = {
        {2, false, edge, L"WhatsApp - Personal 2 - Microsoft Edge"},
        {3, false, edge, L"[z] Google Gemini and 1 more page - Personal 2 - Microsoft Edge"},
        {4, false, L"Microsoft.AutoGenerated.{TASKMGR}", L"Task Manager"},
    };
    ASSERT_EQUALS(tam::ComputeInsertIndex(order, visWithoutGmail, brandNewEdge, 100), INT_MAX);
}

}  // namespace

int main() {
    TestPinnedLandmarksAndReopenBetween();
    TestMultipleExplorerWindowsScrambledReopen();
    TestExplorerRestartSameBootIdIdenticalTitles();
    TestTitleChangedFallbackToAppId();
    TestMergeVisiblePreservesClosedNeighbors();
    TestTsvRoundTripWithSpecialChars();
    TestMultiWindowDynamicBrowserTitles();
    TestSingleWindowVolatileTitles();
    TestNewMultiWindowAppOpensAtEnd();

    if (g_failures == 0) {
        std::cout << "ALL 9 UNIT TESTS PASSED\n";
        return 0;
    }
    std::cerr << g_failures << " ASSERTION(S) FAILED\n";
    return 1;
}
