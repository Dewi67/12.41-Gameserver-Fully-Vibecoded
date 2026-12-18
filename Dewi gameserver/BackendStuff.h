#pragma once

#include <string>
#include <map>
#include <format>
#include <algorithm>
#include <Windows.h>
#include <winhttp.h>

#pragma comment(lib, "winhttp.lib")

using namespace std;

static bool bMcp = true;
static bool bUsingApi = true;
static bool bUsingWebhook = false;


static bool bDontNotifyMMS = false; // if true, the MMS will not be notified of the server going online!

// IF THIS IS TRUE IT WON'T NOTIFY MMS ANYWAY
static bool bStaffGameOnly = false; // if true, it will lock the game to only whitelisted usernames (and ips) from AdminNames and AdminIps


static string Region = "NA";
static string ServerName = "NAEONDefaultSolos"; // EDIT THIS
static int PlayersOnBus = 0;

map<string, int> VbucksToGive{};

#define API_URL "http://127.0.0.1:6666/"
#define MMS_URL "http://127.0.0.1/"
static string VPS_IP = "127.0.0.1"; // don't set this, you are weird

static bool HttpGet(const std::string& Url, std::string* OutResponse = nullptr, long* OutStatusCode = nullptr)
{
	std::wstring WUrl(Url.begin(), Url.end());

	URL_COMPONENTS UrlComponents{};
	UrlComponents.dwStructSize = sizeof(UrlComponents);

	wchar_t HostName[256]{};
	wchar_t UrlPath[2048]{};

	UrlComponents.lpszHostName = HostName;
	UrlComponents.dwHostNameLength = 256;
	UrlComponents.lpszUrlPath = UrlPath;
	UrlComponents.dwUrlPathLength = 2048;

	if (!WinHttpCrackUrl(WUrl.c_str(), 0, 0, &UrlComponents))
		return false;

	HINTERNET Session = WinHttpOpen(L"DewiGameserver/1.0", WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);

	if (!Session)
		return false;

	WinHttpSetTimeouts(Session, 3000, 3000, 3000, 5000);

	HINTERNET Connection = WinHttpConnect(Session, HostName, UrlComponents.nPort, 0);

	if (!Connection)
	{
		WinHttpCloseHandle(Session);
		return false;
	}

	HINTERNET Request = WinHttpOpenRequest(Connection, L"GET", UrlPath, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);

	if (!Request)
	{
		WinHttpCloseHandle(Connection);
		WinHttpCloseHandle(Session);
		return false;
	}

	bool bOk = false;

	if (WinHttpSendRequest(Request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(Request, nullptr))
	{
		bOk = true;

		DWORD StatusCode = 0;
		DWORD StatusCodeSize = sizeof(StatusCode);

		if (WinHttpQueryHeaders(Request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &StatusCode, &StatusCodeSize, WINHTTP_NO_HEADER_INDEX) && OutStatusCode)
			*OutStatusCode = (long)StatusCode;

		if (OutResponse)
		{
			OutResponse->clear();

			DWORD BytesAvailable = 0;

			while (WinHttpQueryDataAvailable(Request, &BytesAvailable) && BytesAvailable > 0)
			{
				std::string Chunk(BytesAvailable, '\0');
				DWORD BytesRead = 0;

				if (!WinHttpReadData(Request, Chunk.data(), BytesAvailable, &BytesRead) || BytesRead == 0)
					break;

				Chunk.resize(BytesRead);
				OutResponse->append(Chunk);
			}
		}
	}

	WinHttpCloseHandle(Request);
	WinHttpCloseHandle(Connection);
	WinHttpCloseHandle(Session);
	return bOk;
}

static string ReplaceString(string str, string substr1, std::string substr2)
{
	for (size_t index = str.find(substr1, 0); index != std::string::npos && substr1.length(); index = str.find(substr1, index + substr2.length()))
		str.replace(index, substr1.length(), substr2);
	return str;
}

class DefaultAPI
{
public:
	DefaultAPI()
	{
	}

	~DefaultAPI()
	{
	}

	FORCEINLINE bool PerformAction(const std::string& Endpoint, std::string* OutResponse = nullptr)
	{
		try
		{
			std::string URL = API_URL + Endpoint;

			if (!HttpGet(URL, OutResponse))
			{
				printf("idk2\n");
				return false;
			}
		}
		catch (...)
		{
			return false;
		}

		return true;
	}

	FORCEINLINE bool PerformActionMMS(const std::string& Endpoint, std::string* OutResponse = nullptr)
	{
		try
		{
			std::string URL = MMS_URL + Endpoint;

			if (!HttpGet(URL, OutResponse))
			{
				printf("idk2\n");
				return false;
			}
		}
		catch (...)
		{
			return false;
		}

		return true;
	}
};

namespace DewiMMSAPI {
		inline bool MarkServerOnlinev2(string REGION, string PlayerCap, string Port, string Session, string Playlist, string CustomCode) {

			std::string Endpoint = std::format("dewi/gs/create/session/{}/{}/{}/{}/{}", REGION, VPS_IP, Port, Playlist, ServerName);

			std::string fullEndpoint = MMS_URL + Endpoint;
			std::string response_body;
			long response_code = 0;

			if (!HttpGet(fullEndpoint, &response_body, &response_code))
				return false;

			return response_code >= 200 && response_code < 300;
		}

		inline bool SetServerStatus(string status) {

			std::string Endpoint = std::format("dewi/gs/status/set/{}/{}", ServerName, status);

			std::string fullEndpoint = MMS_URL + Endpoint;
			std::string response_body;
			long response_code = 0;

			if (!HttpGet(fullEndpoint, &response_body, &response_code))
				return false;

			return response_code >= 200 && response_code < 300;
		}

		
}


	namespace DewiApi
	{
		static DefaultAPI* StaticAPI = nullptr;
		void SetupAPI()
		{
			if (!bUsingApi)
				return;

			StaticAPI = new DefaultAPI();
		}

		void MarkServerOnline(string REGION, string PlayerCap, string Port, string Session, string Playlist, string CustomCode)
		{
			if (StaticAPI)
			{
				std::string Endpoint = std::format("fortnite/api/dewi/add/{}/{}/{}/{}/{}/{}", Session, REGION, Port, Playlist, PlayerCap, CustomCode);
				if (!StaticAPI->PerformAction(Endpoint))
				{
					printf("failed\n");
				}
			}
		}

		// kill yourself you stupid crappy visual studio wannabe.
		void LockGameSession(string Region, string Name)
		{
			if (StaticAPI)
			{
				std::string Enp = std::format("fortnite/api/dewi/lock/{}/{}", Region, Name);
				if (!StaticAPI->PerformAction(Enp))
				{
					printf("failed\n");
				}
			}
		}

		void RemoveSession(string Region, string Name)
		{
			if (StaticAPI)
			{
				std::string Endp = std::format("fortnite/api/dewi/remove/{}/{}", Region, Name);
				if (!StaticAPI->PerformAction(Endp))
				{
					printf("failed\n");
				}
			}
		}

		void AddVbucksOK(string Amount, string PlaylistName, string WinOrNot, string AccountID)
		{
			if (StaticAPI)
			{
				cout << AccountID << endl;
				std::string Endp = std::format("gameserver/add/{}/{}/{}/{}", Amount, PlaylistName, WinOrNot, AccountID);
				string ret = "idajasdkjfa";
				if (!StaticAPI->PerformAction(Endp, &ret))
				{
					printf("failed\n");
				}
				cout << ret << endl;
			}
		}

		void GiveVbucks(string Amount, string PlaylistName, string WinOrNot, string AccountID)
		{
			if (PlayersOnBus > 1)
				AddVbucksOK(Amount, PlaylistName, WinOrNot, AccountID);
			//new thread(AddVbucksOK, Amount, PlaylistName, WinOrNot, AccountID);
		}

		void BanPlayer(string AccountID)
		{
			if (StaticAPI)
			{
				std::string Endp = std::format("gs/ban/{}", AccountID);
				if (!StaticAPI->PerformAction(Endp))
				{
					printf("failed\n");
				}
			}
		}

		bool IsBanned(string AccountID)
		{
			if (!StaticAPI)
				return false;

			std::string Endp = std::format("gs/check/{}", AccountID);
			string OutResponse;
			if (!StaticAPI->PerformAction(Endp, &OutResponse))
			{
				printf("failed\n");
				return true;
			}

			OutResponse.erase(0, OutResponse.find_first_not_of(" \t\r\n"));
			OutResponse.erase(OutResponse.find_last_not_of(" \t\r\n") + 1);

			return OutResponse == "true";
		}
	}

	//hosting@gmail.com
	//3d7972759df74270bac6b09f992dd7b1