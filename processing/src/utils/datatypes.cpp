#define CPPHTTPLIB_OPENSSL_SUPPORT
#include "datatypes.h"
#include "httplib.h"

std::string extractJsonString(const std::string& json, const std::string& key)
{
	size_t keyPosition =  json.find(R"(")" + key + R"(")");

	if (keyPosition == std::string::npos){
		return "";
	}

	size_t colonPos = json.find(R"(:)", keyPosition);
	if (colonPos == std::string::npos){
		return "";
	}

	size_t startValue = json.find(R"(")", colonPos);
	if (startValue == std::string::npos){
		return "";
	}
	startValue++;

	size_t lastValue = json.find(R"(")",  startValue) ;
	if(lastValue == std::string::npos){
		return "";
	}

	return json.substr(startValue, lastValue - startValue);
}

std::string getResults(const std::string& json)
{
	size_t resultsPosition = json.find(R"("results")");
	std::string results = "{" + json.substr(resultsPosition);
	return results;
}

RequestResponse Patron::create()
{
	D1* d1 = D1::getDatabase();
	
	std::string usernamePayload = R"(")" + this->username_ + R"(")";
	RequestResponse usernameExist = d1->searchTable("Patron", { "username" }, usernamePayload);
	if (usernameExist.code == 200)
	{
		std::cerr << "[Patron] Error creating new account: Username Taken." << std::endl;
		return { R"({ "message": "Username taken" })", 409 };
	}
	else if (usernameExist.code = 404)
	{
		std::string payload =
			R"(")" +
			this->username_ + R"(", ")" +
			this->password_ + R"(", ")" +
			this->firstName_ + R"(", ")" +
			this->lastName_ + R"(")";

		RequestResponse d1Res = d1->addToTable("Patron", payload);
		std::cout << "[Patron] D1 returned with code: " << d1Res.code 
		<< " and body: " << d1Res.body << std::endl;	
		return d1Res;
	}
	else
	{
		std::cerr << "[Patron] Error creating new account: " << usernameExist.body  
		<< " Code: " << usernameExist.code << std::endl;
		return { R"({ "message": "Unknown error creating patron account" })", usernameExist.code };
	}
}
RequestResponse Patron::login()
{
	D1* d1 = D1::getDatabase();
	std::string payload = R"(")" + this->username_ + R"(", ")" + this->password_ + R"(")";
	RequestResponse accountLookup = d1->searchTable("Patron", { "username", "password" }, payload);
	if (accountLookup.code == 404)
	{
		return { R"({ "message": "Invalid username or password" })", 404 };
	}
	return accountLookup;
}

D1* D1::getDatabase()
{
	static D1 instance;
	return &instance;
}

RequestResponse D1::addToTable(const std::string& table, const std::string& data) 
{
	std::lock_guard<std::mutex> guard(mtx); 
	const char* env_key = std::getenv("GADGET_LITE_API_KEY");
	if (!env_key)
	{
		std::cerr << "Error: GADGET_LITE_API_KEY environment variable is not set!" << std::endl;
		return { R"({ "message": "Web Server doesn't have correct API key" })", 400 };
	}

	httplib::Client cli("https://api.gadget-lite.stream");

	httplib::Headers headers = {
		{ "X-API-Key", env_key }
	};

	AddToTable* tableLogic = nullptr;
	if (table == "Patron")
	{
		tableLogic = new PatronTable;
	}
	else if (tableLogic == nullptr)
	{
		return { R"({ "message": "Table not in database" })", 400 };
	}

	RequestResponse tableResult = tableLogic->addToTable(data);

	delete tableLogic;

	if (tableResult.code != 200)
	{
		return tableResult;
	}

	auto backendRes = cli.Post("/api/sql", headers, tableResult.body, "application/json");

	if (!backendRes)
	{
		std::cerr << "[D1] HTTP request failed, error code: "
			<< static_cast<int>(backendRes.error()) << std::endl;
		return { R"({ "message": "Backend Connection Error" })", 502 };
	}

	if (backendRes->status != 200)
	{
		std::cerr << "[D1] HTTP status " << backendRes->status
			<< " body: " << backendRes->body << std::endl;
		return { R"({ "message": "Backend Connection Error" })", backendRes->status };
	}	
	std::cout << "[D1] Posted: " << data << " to " << table << " table" << std::endl;
	return { R"({ "message": "Success" })", 200 };
}

//RequestResponse removeFromTable(std::string table, std::string paramaters);

RequestResponse D1::searchTable(const std::string& table, const std::vector<std::string>& columns, const std::string& data) 
{
	std::lock_guard<std::mutex> guard(mtx); 
    const char* env_key = std::getenv("GADGET_LITE_API_KEY");
    if (!env_key)
    {
        std::cerr << "Error: GADGET_LITE_API_KEY environment variable is not set!" << std::endl;
        return { "Web Server doesn't have correct API key", 400 };
    }

    httplib::Client cli("https://api.gadget-lite.stream");

    httplib::Headers headers = {
        { "X-API-Key", env_key }
    };

    SearchTable* tableLogic = nullptr;
    if (table == "Patron")
    {
        tableLogic = new PatronTable;
    }
    else if (tableLogic == nullptr)
    {
        return { R"({ "message": "Table not in database" })", 400 };
    }

    RequestResponse tableResult = tableLogic->searchTable(columns, data);

    delete tableLogic;

    if (tableResult.code != 200)
    {
        return tableResult;
    }

    auto backendRes = cli.Post("/api/sql", headers, tableResult.body, "application/json");

    if (!backendRes)
    {
        std::cerr << "[D1] HTTP request failed, error code: "
            << static_cast<int>(backendRes.error()) << std::endl;
		return { R"({ "message": "Backend Connection Error" })", 502 };
    }

    if (backendRes->status != 200)
    {
        std::cerr << "[D1] HTTP status " << backendRes->status
            << " body: " << backendRes->body << std::endl;
		return { R"({ "message": "Backend Connection Error" })", backendRes->status };
    }

    std::cout << "[D1] Searched: " << data << " from " << table << " table" << std::endl;
	std::string results = extractJsonString(backendRes->body, "results");
	//std::cout << "Original response: " << backendRes->body << "\nSearch results: " << getResults(backendRes->body) << std::endl;
	if (results == "")
	{
    	return { R"({ "message": "Data not found" })", 404 };
	}
	return { R"({ "message": "Success" })", 200 };
}

RequestResponse PatronTable::addToTable(const std::string& data) 
{
	// "sql": "CREATE TABLE IF NOT EXISTS PatronAccount (ID INTEGER PRIMARY KEY, username TEXT, password TEXT, firstName TEXT, lastName TEXT)", "params": []}
	std::string statement = R"({ "sql": "INSERT INTO PatronAccount (username, password, firstName, lastName) VALUES (?, ?, ?, ?);", "params": [)" +
	data + R"(] })";
	return { statement, 200 };
}

RequestResponse PatronTable::searchTable(const std::vector<std::string>& columns, const std::string& data)
{
	if (columns.empty())
    {
        return { "", 400 };
    }

    std::string selectList;
    std::string whereClause;

    for (size_t i = 0; i < columns.size(); ++i)
    {
        if (i > 0)
        {
            selectList += ", ";
            whereClause += " OR ";
        }
        selectList += columns[i];
        whereClause += columns[i] + " = ?";
	}
	std::string statement =
        R"({ "sql": "SELECT )" + selectList +
        R"( FROM PatronAccount WHERE )" + whereClause +
        R"(;", "params": [)" + data + R"(] })";

	std::cout << statement << std::endl;
	return { statement, 200 };
}

RequestResponse PatronTable::removeFromTable(const std::string& primaryKey) 
{
	std::string statement = "";
	return { statement, 200 };
}
