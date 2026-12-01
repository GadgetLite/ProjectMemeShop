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
	if (!results.empty() && results.back() == '}') {
    	results.pop_back();
	}
	return results;
}

std::string Meme::stringify()
{
	std::string memeString = 
		R"(")" + 
		this->title_ + R"(", ")" + 
		this->description_ + R"(", ")" +
		std::to_string(this->price_) + R"(", ")" + 
		this->image_ + R"(", ")" +
		std::to_string(this->createdByAdminID_) + R"(")";
		
	return memeString;
}

RequestResponse ShoppingCart::addToCart(std::string memeID)
{
	D1* d1 = D1::getDatabase();
	
	std::string payload = 
		R"(")" +
		extractJsonString(memeID, "memeId") + R"(", ")" +
		std::to_string(this->cartID_) + R"(")";
	RequestResponse d1Res = d1->addToTable("Cart", payload);
		std::cout << "[ShoppingCart] D1 returned with code: " << d1Res.code 
		<< " and body: " << d1Res.body << std::endl;	
	return d1Res;
}

RequestResponse ShoppingCart::removeFromCart(int memeID)
{
	return { "", 200 };
}

RequestResponse ShoppingCart::getCart()
{
	D1* d1 = D1::getDatabase();	
	std::string payload = R"(")" + std::to_string(this->cartID_) + R"(")";
	RequestResponse d1Res = d1->searchTable("Cart", { }, payload);
	
	std::cout << "[ShoppingCart] D1 returned with code: " << d1Res.code 
		<< " and body: " << d1Res.body << std::endl;	
	return d1Res;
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
	
	std::string usernamePayload = R"(")" + this->username_ + R"(")";
	RequestResponse usernameLookup = d1->searchTable("Patron", { "username" }, usernamePayload);
	if (usernameLookup.code == 404)
	{
		std::cerr << "[Patron] Error logging in: username incorrect" << std::endl;
		return { R"({ "message": "Invalid username or password" })", 404 };
	}
	
	std::string passwordPayload = R"(")" + this->password_ + R"(")";
	RequestResponse passwordLookup = d1->searchTable("Patron", { "password" }, passwordPayload);
	if (passwordLookup.code == 404)
	{
		std::cerr << "[Patron] Error logging in: password incorrect" << std::endl;
		return { R"({ "message": "Invalid username or password" })", 404 };
	}
	std::cout << "[Patron] D1 returned with code: " << usernameLookup.code << " and body: " 
	<< usernameLookup.body << std::endl;
	
	this->patronID_ = std::stoi(usernameLookup.body);
	
	return usernameLookup;
}

RequestResponse Admin::login()
{
    D1* d1 = D1::getDatabase();

    std::string usernamePayload = R"(")" + this->username_ + R"(")";
    RequestResponse usernameLookup = d1->searchTable("Admin", { "username" }, usernamePayload);
    if (usernameLookup.code == 404)
    {
        std::cerr << "[Admin] Error logging in: username incorrect" << std::endl;
        return { R"({ "message": "Invalid username or password" })", 404 };
    }

    std::string passwordPayload = R"(")" + this->password_ + R"(")";
    RequestResponse passwordLookup = d1->searchTable("Admin", { "password" }, passwordPayload);
    if (passwordLookup.code == 404)
    {
        std::cerr << "[Admin] Error logging in: password incorrect" << std::endl;
        return { R"({ "message": "Invalid username or password" })", 404 };
    }
    std::cout << "[Admin] D1 returned with code: " << usernameLookup.code << " and body: "
    << usernameLookup.body << std::endl;
	
	this->adminID_ = std::stoi(usernameLookup.body);

    return usernameLookup;
}

RequestResponse Admin::addMeme(Meme meme, const std::string& data)
{
	R2* r2 = R2::getDatabase();
	
	RequestResponse r2Res = r2->addObject(meme.getImage(), data);
	if (r2Res.code != 200)
	{
		std::cerr << "[Admin] Error with uploading object to R2: " << r2Res.body 
		<< " Code: " << r2Res.code << std::endl;
		return r2Res;
	}
    
	D1* d1 = D1::getDatabase();
	std::string memeString = meme.stringify();
	
	RequestResponse d1Res = d1->addToTable("Meme", memeString);
	
	std::cout << "[Admin] D1 returned with code: " << d1Res.code
	<< " and body: " << d1Res.body << std::endl;	
	
	return { d1Res.body, 200 };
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
	else if (table == "Meme")
	{
		tableLogic = new MemeTable;
	}
	else if (table == "Cart")
	{
		tableLogic = new ShoppingCartTable;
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
	else if (table == "Admin")
	{
		tableLogic = new AdminTable;
	}
	else if (table == "Meme")
	{
		tableLogic = new MemeTable;
	}
	else if (table == "Cart")
	{
		tableLogic = new ShoppingCartTable;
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
	if (results == "")
	{
    	return { R"({ "message": "Data not found" })", 404 };
	}
	if (table == "Meme" || table == "Cart")
	{
		std::string results = getResults(backendRes->body);
		return { results, 200 };
	}
	std::size_t key = backendRes->body.find(R"("ID")");
	std::size_t colonPos = backendRes->body.find(R"(:)", key);
	std::string ID(1, backendRes->body.at(colonPos + 1));
	return { ID, 200 };
}

R2* R2::getDatabase()
{
	static R2 instance;
	return &instance;
}

RequestResponse R2::addObject(const std::string& key, const std::string& data)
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
	
    auto backendRes = cli.Put("/api/upload/" + key, headers, data, "application/json");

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
	return { R"({ "message": "Success" })", 200 };
}

RequestResponse R2::removeObject(const std::string& key)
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

    auto backendRes = cli.Delete("/api/blob/" + key, headers);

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
	return { R"({ "message": "Success" })", 200 };
}

RequestResponse R2::searchObject(const std::string& key)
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

    auto backendRes = cli.Get("/api/blob/" + key, headers);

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
	return { backendRes->body, 200 };
}

RequestResponse PatronTable::addToTable(const std::string& data) 
{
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
        R"({ "sql": "SELECT ID, )" + selectList +
        R"( FROM PatronAccount WHERE )" + whereClause +
        R"(;", "params": [)" + data + R"(] })";

	std::cout << statement << std::endl;
	return { statement, 200 };
}

RequestResponse AdminTable::searchTable(const std::vector<std::string>& columns, const std::string& data)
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
        R"({ "sql": "SELECT ID, )" + selectList +
        R"( FROM AdminAccount WHERE )" + whereClause +
        R"(;", "params": [)" + data + R"(] })";

    std::cout << statement << std::endl;
    return { statement, 200 };
}

RequestResponse MemeTable::addToTable(const std::string& data)
{
	std::string statement = R"({ "sql": "INSERT INTO Meme (title, description, price, image, createdByAdminID) VALUES (?, ?, ?, ?, ?);", "params": [)" +
	data + R"(] })";
	return { statement, 200 };
}

RequestResponse MemeTable::searchTable(const std::vector<std::string>& columns, const std::string& data)
{
	std::string statement = R"({ "sql": "SELECT * FROM Meme;", "params": [] })";
    
	std::cout << statement << std::endl;
	return { statement, 200 };
}

RequestResponse ShoppingCartTable::addToTable(const std::string& data)
{
	std::string statement = R"({ "sql": "INSERT INTO Cart (memeID, patronID) VALUES (?, ?);", "params": [)" +
		data + R"(] })";
    
	std::cout << statement << std::endl;
	return { statement, 200 };
}

RequestResponse ShoppingCartTable::searchTable(const std::vector<std::string>& columns, const std::string& data)
{
	std::string statement = R"({ "sql": "SELECT Meme.* FROM Cart JOIN Meme ON Meme.ID = Cart.memeID WHERE Cart.patronID = ?;", "params": [)" +
    data + R"(] })";
    
	std::cout << statement << std::endl;
	return { statement, 200 };
}
