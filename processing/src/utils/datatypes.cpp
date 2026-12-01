/**
 * @file datatypes.h 
 * @author Samuel Kalarash
 * @author Hayden Botine
 * @date 11/30/2026
 * @brief Handles class implementations for all classes used with the project for interfacing and business logic.
 * @details Interacts with Cloudflare's D1 and R2 database directly, creates SQL statements, handles parsing JSON
 * and sending RequestResponse status codes and body.
 */

#define CPPHTTPLIB_OPENSSL_SUPPORT
#include "datatypes.h"
#include "httplib.h"

/**
 * @brief Handles the extracting of a value from a JSON document via a key.
 * @param json - A JSON string
 * @param key - A potential key found within the JSON document.
 * @return string with the data/value associated with the key, empty string otherwise.
 */
std::string extractJsonString(const std::string& json, const std::string& key)
{
	// Searches for where the key is located within the JSON string.
	size_t keyPosition =  json.find(R"(")" + key + R"(")");

	if (keyPosition == std::string::npos){ // If the key wasn't found.
		return "";
	}
	
	// Try and find the colon associated with the JSON formatting.
	size_t colonPos = json.find(R"(:)", keyPosition);
	if (colonPos == std::string::npos){ // If the colon wasn't found.
		return "";
	}
	
	// Find the starting position of where the data is located by the quotation mark.
	size_t startValue = json.find(R"(")", colonPos);
	if (startValue == std::string::npos){ // If the start position of the data wasn't found.
		return "";
	}
	startValue++; // Get the position right after the first quotation mark.
	
	// Find the end position of where the data is located by the quotation mark.
	size_t lastValue = json.find(R"(")", startValue);
	if(lastValue == std::string::npos){ // If the end position of the data wasn't found.
		return "";
	}
	
	// Return the data within the quotation marks.
	return json.substr(startValue, lastValue - startValue);
}

/**
 * @brief Allows the user to get the results of a D1 query.
 * @details Handles parsing the JSON string sent by a query to Cloudflare's D1 to find the 
 * JSON that should be returned for processing.
 * @param json Takes the JSON string from the query.
 * @return string of the parsed JSON string.
 */
std::string getResults(const std::string& json)
{
	// Search for the position of the results key in the inputted JSON string.
	size_t resultsPosition = json.find(R"("results")");
	// Generate a substring of the JSON and add a brace for JSON formatting.
	std::string results = "{" + json.substr(resultsPosition);
	if (!results.empty() && results.back() == '}') { 
    	results.pop_back(); // Remove the extra brace from the original JSON string for formatting.
	}
	return results;
}

/**
 * @brief Creates a comma seperate string of the attributes in Meme.
 * @return string of the comma seperated string of the attributes in Meme.
 */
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

/**
 * @brief Takes a memeID and interfaces with D1 to update the Cart table with a new memeID.
 * @param Takes the memeID in string format from the frontend,
 * @return RequestResponse of the body and status code from the D1 query.
 */
RequestResponse ShoppingCart::addToCart(std::string memeID)
{
	D1* d1 = D1::getDatabase(); // Interface with the D1 singleton.
	
	// Generate a string payload of the memeID and the cartID.
	std::string payload = 
		R"(")" +
		extractJsonString(memeID, "memeId") + R"(", ")" +
		std::to_string(this->cartID_) + R"(")";
	// Send the payload to the Cart table via D1 and get a response back.
	RequestResponse d1Res = d1->addToTable("Cart", payload);
	std::cout << "[ShoppingCart] D1 returned with code: " << d1Res.code 
		<< " and body: " << d1Res.body << std::endl;	
	return d1Res;
}

// Not implemented.
RequestResponse ShoppingCart::removeFromCart(int memeID)
{
	return { "", 200 };
}

/**
 * @brief Runs a D1 query to get all the memes found within the cart.
 * @return RequestResponse of the body and status code from the D1 query.
 */
RequestResponse ShoppingCart::getCart()
{
	D1* d1 = D1::getDatabase();	// Interface with the D1 singleton.
	// Generate a string payload of the cartID.
	std::string payload = R"(")" + std::to_string(this->cartID_) + R"(")";
	// Send the payload to the Cart table via D1 and get a response back.
	RequestResponse d1Res = d1->searchTable("Cart", { }, payload);
	
	std::cout << "[ShoppingCart] D1 returned with code: " << d1Res.code 
		<< " and body: " << d1Res.body << std::endl;	
	return d1Res;
}

/**
 * @brief Runs multiple D1 queries to see if an account exists, then to generate the patron account.
 * @return RequestResponse of the body and status code from the D1 query, a custom body and status code of an error otherwise.
 */
RequestResponse Patron::create()
{
	D1* d1 = D1::getDatabase(); // Interface with the D1 singleton.
	
	// Generate a string payload of the patron's username.
	std::string usernamePayload = R"(")" + this->username_ + R"(")";
	// Send the payload to the PatronAccount table via D1 and get a response back.
	RequestResponse usernameExist = d1->searchTable("Patron", { "username" }, usernamePayload);
	if (usernameExist.code == 200) // If the username is found in D1.
	{
		std::cerr << "[Patron] Error creating new account: Username Taken." << std::endl;
		return { R"({ "message": "Username taken" })", 409 };
	}
	else if (usernameExist.code = 404) // If the username was not found in D1.
	{
		// Generate a payload of the username, password, firstname, lastname of the Patron.
		std::string payload =
			R"(")" +
			this->username_ + R"(", ")" +
			this->password_ + R"(", ")" +
			this->firstName_ + R"(", ")" +
			this->lastName_ + R"(")";
		// Send the payload to the Patron table via D1 for processing and receive a response.
		RequestResponse d1Res = d1->addToTable("Patron", payload);
		std::cout << "[Patron] D1 returned with code: " << d1Res.code 
			<< " and body: " << d1Res.body << std::endl;	
		return d1Res;
	}
	else // If any other error was caught.
	{
		std::cerr << "[Patron] Error creating new account: " << usernameExist.body  
			<< " Code: " << usernameExist.code << std::endl;
		return { R"({ "message": "Unknown error creating patron account" })", usernameExist.code };
	}
}

/**
 * @brief Attempt to log the patron into an account by sending queries to the PatronAccount table via D1.
 * @return RequestResponse of the body and status code from the D1 query, a custom body and status code of an error otherwise.
 */
RequestResponse Patron::login()
{
	D1* d1 = D1::getDatabase(); // Interface with the D1 singleton.
	
	// Generate a string payload of the Patron's username.
	std::string usernamePayload = R"(")" + this->username_ + R"(")";
	// Send the payload to D1 for processing and receive a response back.
	RequestResponse usernameLookup = d1->searchTable("Patron", { "username" }, usernamePayload);
	if (usernameLookup.code == 404) // If the username wasn't found.
	{
		std::cerr << "[Patron] Error logging in: username incorrect" << std::endl;
		return { R"({ "message": "Invalid username or password" })", 404 };
	}
	// Generate a string payload of the Patron's password.
	std::string passwordPayload = R"(")" + this->password_ + R"(")";
	// Send the payload to D1 for processing and receive a response back.
	RequestResponse passwordLookup = d1->searchTable("Patron", { "password" }, passwordPayload);
	if (passwordLookup.code == 404) // If the password is not found.
	{
		std::cerr << "[Patron] Error logging in: password incorrect" << std::endl;
		return { R"({ "message": "Invalid username or password" })", 404 };
	}
	std::cout << "[Patron] D1 returned with code: " << usernameLookup.code << " and body: " 
		<< usernameLookup.body << std::endl;
	
	// Set the patronID of the object to be one returned by D1.
	this->patronID_ = std::stoi(usernameLookup.body);
	
	return usernameLookup; // patronID in JSON format.
}
/**
 * @brief Attempt to log the admin into an account by sending queries to the AdminAccount table via D1.
 * @return RequestResponse of the body and status code from the D1 query, a custom body and status code of an error otherwise.
 */
RequestResponse Admin::login()
{
    D1* d1 = D1::getDatabase(); // Interface with the D1 singleton.

	// Generate a string payload of the admin's username.
    std::string usernamePayload = R"(")" + this->username_ + R"(")";
	// Send the payload to D1 for processing and receive a response back.
    RequestResponse usernameLookup = d1->searchTable("Admin", { "username" }, usernamePayload);
    if (usernameLookup.code == 404) // If the username wasnt't found.
    {
        std::cerr << "[Admin] Error logging in: username incorrect" << std::endl;
        return { R"({ "message": "Invalid username or password" })", 404 };
    }
	// Generate a string payload of the admin's password.
    std::string passwordPayload = R"(")" + this->password_ + R"(")";
	// Send the payload to D1 for processing and receive a response back.
    RequestResponse passwordLookup = d1->searchTable("Admin", { "password" }, passwordPayload);
    if (passwordLookup.code == 404) // If the password isn't found.
    {
        std::cerr << "[Admin] Error logging in: password incorrect" << std::endl;
        return { R"({ "message": "Invalid username or password" })", 404 };
    }
    std::cout << "[Admin] D1 returned with code: " << usernameLookup.code << " and body: "
    	<< usernameLookup.body << std::endl;
	
	// Set the adminID of the object to be one returned by D1.
	this->adminID_ = std::stoi(usernameLookup.body);

    return usernameLookup;
}

/**
 * @brief Allows and Admin to add a meme and a file to D1 and R2 respectively.
 * @details The meme's attributes (gotten via stringify) are sent to D1.
 * The file and it's metadata is sent to R2.
 * @param meme Takes a meme object for calling stringify on it.
 * @param data Takes a file and its meta data.
 * @return RequestResponse of the body and status code from the D1 query, a custom body and status code of an error otherwise.
 */
RequestResponse Admin::addMeme(Meme meme, const std::string& data)
{
	R2* r2 = R2::getDatabase(); // Interface with the R2 Singleton.
	
	// Send a query with the image file name as a key and the file as the data to R2.
	RequestResponse r2Res = r2->addObject(meme.getImage(), data); // Receives a response from R2.
	if (r2Res.code != 200) // If there was an error uploading the file to R2.
	{
		std::cerr << "[Admin] Error with uploading object to R2: " << r2Res.body 
			<< " Code: " << r2Res.code << std::endl;
		return r2Res;
	}
    
	D1* d1 = D1::getDatabase(); // Interface with the D1 singleton.
	std::string memeString = meme.stringify(); // Convert the meme's attributes into a string.
	
	// Send the meme's metadata to the Meme table via D1.
	RequestResponse d1Res = d1->addToTable("Meme", memeString);
	
	std::cout << "[Admin] D1 returned with code: " << d1Res.code
		<< " and body: " << d1Res.body << std::endl;	
	
	return d1Res; // Success
}

/**
 * @brief Handle initializing the D1 Singleton.
 * @return Returns a pointer to the instance of the singleton.
 */
D1* D1::getDatabase()
{
	static D1 instance;
	return &instance;
}

/**
 * @brief Allows for a caller to add data to a table defined in Cloudflare's D1 database.
 * @details Directly interfaces and sends SQL statements to the Cloudflare worker which 
 * sends the statements directly to the D1 database.
 * @param table Takes a string alias for the table the user wants to write to.
 * @param data Takes the parameters for the SQL statement.
 * @return RequestResponse of the body and status code from the D1 query, a custom body and status code of an error otherwise.
 */
RequestResponse D1::addToTable(const std::string& table, const std::string& data) 
{
	std::lock_guard<std::mutex> guard(mtx); // Only allows one thread/request to be processed at a time.
	// Get the API key from a Linux environment variable.
	const char* env_key = std::getenv("GADGET_LITE_API_KEY");
	if (!env_key)
	{
		std::cerr << "Error: GADGET_LITE_API_KEY environment variable is not set!" << std::endl;
		return { R"({ "message": "Web Server doesn't have correct API key" })", 400 };
	}

	httplib::Client cli("https://api.gadget-lite.stream"); // Creates a web client to the Cloudflare Worker.
	
	// Generate a header with the API key.
	httplib::Headers headers = {
		{ "X-API-Key", env_key }
	};

	AddToTable* tableLogic = nullptr; // Create an instance of the AddToTable interface.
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
	
	// Directly send the parameters to the class that implemented the interface and receive an SQL statement back.
	RequestResponse tableResult = tableLogic->addToTable(data); 

	delete tableLogic; // Clean up interface pointer.

	if (tableResult.code != 200) // If there was an error.
	{
		return tableResult;
	}
	// Send the SQL statement to the Cloudflare worker alongside the API Key.
	auto backendRes = cli.Post("/api/sql", headers, tableResult.body, "application/json");

	if (!backendRes) // If the worker didn't generate a response.
	{
		std::cerr << "[D1] HTTP request failed, error code: "
			<< static_cast<int>(backendRes.error()) << std::endl;
		return { R"({ "message": "Backend Connection Error" })", 502 };
	}

	if (backendRes->status != 200) // If the worker generated a bad response.
	{
		std::cerr << "[D1] HTTP status " << backendRes->status
			<< " body: " << backendRes->body << std::endl;
		return { R"({ "message": "Backend Connection Error" })", backendRes->status };
	}	
	std::cout << "[D1] Posted: " << data << " to " << table << " table" << std::endl;
	return { R"({ "message": "Success" })", 200 };
}

/**
 * @brief Allows for a caller to search for data from a table defined in Cloudflare's D1 database.
 * @details Directly interfaces and sends SQL statements to the Cloudflare worker which 
 * sends the statements directly to the D1 database.
 * @param table Takes a string alias for the table the user wants to read from.
 * @param columns Takes a list of all the columns the user wants to read from.
 * @param data Takes the parameters for the SQL statement.
 * @return RequestResponse of the body and status code from the D1 query, a custom body and status code of an error otherwise.
 */
RequestResponse D1::searchTable(const std::string& table, const std::vector<std::string>& columns, const std::string& data) 
{
	std::lock_guard<std::mutex> guard(mtx); // Only allows one thread/process to be processed at a time.
    const char* env_key = std::getenv("GADGET_LITE_API_KEY"); // Gets the Linux environment variable for the API key.
    if (!env_key)
    {
        std::cerr << "Error: GADGET_LITE_API_KEY environment variable is not set!" << std::endl;
        return { "Web Server doesn't have correct API key", 400 };
    }

    httplib::Client cli("https://api.gadget-lite.stream"); // Create a client connection with Cloudflare's Worker.

	// Generates headers with the API key.
    httplib::Headers headers = {
        { "X-API-Key", env_key }
    };

    SearchTable* tableLogic = nullptr; // Creates an instance of the interface.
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
	
	// Has the class that defined that inherits from the intereface generate an SQL statement using columns and parameters.
    RequestResponse tableResult = tableLogic->searchTable(columns, data);
	
    delete tableLogic; // Clean up the interface pointer.

    if (tableResult.code != 200) // If there was an error.
    {
        return tableResult;
    }
	
	// Make a client connection with the Cloudflare Worker with the SQL statement and the API key and receive a response. 
    auto backendRes = cli.Post("/api/sql", headers, tableResult.body, "application/json");

    if (!backendRes) // If the worker didn't generate a response.
    {
        std::cerr << "[D1] HTTP request failed, error code: "
            << static_cast<int>(backendRes.error()) << std::endl;
		return { R"({ "message": "Backend Connection Error" })", 502 };
    }

    if (backendRes->status != 200) // If the worker generated a bad response.
    {
        std::cerr << "[D1] HTTP status " << backendRes->status
            << " body: " << backendRes->body << std::endl;
		return { R"({ "message": "Backend Connection Error" })", backendRes->status };
    }

    std::cout << "[D1] Searched: " << data << " from " << table << " table" << std::endl;
	// Get the data from the results key in the worker response.
	std::string results = extractJsonString(backendRes->body, "results"); 
	if (results == "") // If results is empty.
	{
    	return { R"({ "message": "Data not found" })", 404 };
	}
	if (table == "Meme" || table == "Cart")
	{
		std::string results = getResults(backendRes->body);
		return { results, 200 };
	}
	// Find the ID element in the backend response.
	std::size_t key = backendRes->body.find(R"("ID")");
	// Parse the colon.
	std::size_t colonPos = backendRes->body.find(R"(:)", key);
	// Get the ID of the result.
	std::string ID(1, backendRes->body.at(colonPos + 1));
	return { ID, 200 };
}

/**
 * @brief Handle initializing the R2 Singleton.
 * @return Returns a pointer to the instance of the singleton.
 */
R2* R2::getDatabase()
{
	static R2 instance;
	return &instance;
}

/**
 * @brief Allows for a caller to add a file/object with a key to Cloudflare's R2 database.
 * @details Directly interfaces and sends a PUT request to the Cloudflare worker which 
 * gets handled in the R2 database.
 * @param key Takes a key string of where the object will be located.
 * @param data Takes the file/object that the caller sends.
 * @return RequestResponse of the body and status code from the D1 query, a custom body and status code of an error otherwise.
 */
RequestResponse R2::addObject(const std::string& key, const std::string& data)
{
	std::lock_guard<std::mutex> guard(mtx); // Allows for only one thread/interaction at a time.
    const char* env_key = std::getenv("GADGET_LITE_API_KEY"); // Get the Linux environment variable for the API Key.
    if (!env_key)
    {
        std::cerr << "Error: GADGET_LITE_API_KEY environment variable is not set!" << std::endl;
        return { "Web Server doesn't have correct API key", 400 };
    }

    httplib::Client cli("https://api.gadget-lite.stream"); // Sets up a client connection with the Cloudflare Worker.
	
	// Generates a header with the API key.
    httplib::Headers headers = {
        { "X-API-Key", env_key }
    };
	// Sends a PUT request to the Cloudflare worker with the API key, file, and object key and receives a response.
    auto backendRes = cli.Put("/api/upload/" + key, headers, data, "application/json");

    if (!backendRes) // If the worker didn't generate a response
    {
        std::cerr << "[D1] HTTP request failed, error code: "
            << static_cast<int>(backendRes.error()) << std::endl;
		return { R"({ "message": "Backend Connection Error" })", 502 };
    }

    if (backendRes->status != 200) // If the worker generated a bad response.
    {
        std::cerr << "[D1] HTTP status " << backendRes->status
            << " body: " << backendRes->body << std::endl;
		return { R"({ "message": "Backend Connection Error" })", backendRes->status };
    }
	return { R"({ "message": "Success" })", 200 };
}
/**
 * @brief Allows for a caller to remove a file/object with a key from Cloudflare's R2 database.
 * @details Directly interfaces and sends a DELETE request to the Cloudflare worker which 
 * gets handled in the R2 database.
 * @param key Takes a key string of where the object is located.
 * @return RequestResponse of the body and status code from the D1 query, a custom body and status code of an error otherwise.
 */
RequestResponse R2::removeObject(const std::string& key)
{
	std::lock_guard<std::mutex> guard(mtx); // Only allows one interaction/thread to happen at a time.
    const char* env_key = std::getenv("GADGET_LITE_API_KEY"); // Get the Linux environment variable of the API Key.
    if (!env_key)
    {
        std::cerr << "Error: GADGET_LITE_API_KEY environment variable is not set!" << std::endl;
        return { "Web Server doesn't have correct API key", 400 };
    }
	
    httplib::Client cli("https://api.gadget-lite.stream"); // Make a client connection with the Cloudflare Worker.
	
	// Generate a header with the API Key.
    httplib::Headers headers = {
        { "X-API-Key", env_key }
    };
	
	// Send a DELETE request to the client with the key and API Key and receive a response back.
    auto backendRes = cli.Delete("/api/blob/" + key, headers);

    if (!backendRes) // If the client had no response.
    {
        std::cerr << "[D1] HTTP request failed, error code: "
            << static_cast<int>(backendRes.error()) << std::endl;
		return { R"({ "message": "Backend Connection Error" })", 502 };
    }

    if (backendRes->status != 200) // If the client had a bad response.
    {
        std::cerr << "[D1] HTTP status " << backendRes->status
            << " body: " << backendRes->body << std::endl;
		return { R"({ "message": "Backend Connection Error" })", backendRes->status };
    }
	return { R"({ "message": "Success" })", 200 };
}

/**
 * @brief Allows for a caller to seach a file/object with a key from Cloudflare's R2 database.
 * @details Directly interfaces and sends a GET request to the Cloudflare worker which 
 * gets handled in the R2 database.
 * @param key Takes a key string of where the object is located.
 * @return RequestResponse of the body and status code from the D1 query, a custom body and status code of an error otherwise.
 */
RequestResponse R2::searchObject(const std::string& key)
{
	std::lock_guard<std::mutex> guard(mtx); // Only allows one interaction or thread to happen at a time.
    const char* env_key = std::getenv("GADGET_LITE_API_KEY"); // Get the Linux environment variable of the API Key.
    if (!env_key)
    {
        std::cerr << "Error: GADGET_LITE_API_KEY environment variable is not set!" << std::endl;
        return { "Web Server doesn't have correct API key", 400 };
    }
	
    httplib::Client cli("https://api.gadget-lite.stream"); // Creates a client connection with the Cloudflare Worker.
	
	// Generates a header with the API Key.
    httplib::Headers headers = {
        { "X-API-Key", env_key }
    };
	
	// Send a GET request to the Cloudflare Worker with the key and API Key.
    auto backendRes = cli.Get("/api/blob/" + key, headers);

    if (!backendRes) // If the client didn't send a response.
    {
        std::cerr << "[D1] HTTP request failed, error code: "
            << static_cast<int>(backendRes.error()) << std::endl;
		return { R"({ "message": "Backend Connection Error" })", 502 };
    }

    if (backendRes->status != 200) // If the client had a bad response.
    {
        std::cerr << "[D1] HTTP status " << backendRes->status
            << " body: " << backendRes->body << std::endl;
		return { R"({ "message": "Backend Connection Error" })", backendRes->status };
    }
	return { backendRes->body, 200 };
}

/**
 * @brief Generates a SQL statement for adding to the Patron table.
 * @details Adds data via parameters into the username, password, firstName, and lastName fields.
 * @param data Takes the parameters for the SQL statement.
 * @return RequestResponse of the SQL statement and a status code 200 (Successful).
 */
RequestResponse PatronTable::addToTable(const std::string& data) 
{
	std::string statement = R"({ "sql": "INSERT INTO PatronAccount (username, password, firstName, lastName) VALUES (?, ?, ?, ?);", "params": [)" +
	data + R"(] })";
	return { statement, 200 };
}

/**
 * @brief Generates a SQL statement for searching the Patron table.
 * @details Assembles a statement using the columns in the selectList and whereClause as well as 
 * using data as parameters.
 * @param columns Takes a list of all the columns the caller wants to search with. 
 * @param data Takes the parameters for the SQL statement.
 * @return RequestResponse of the SQL statement and a status code 200 (Successful).
 */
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
            selectList += ", "; // Add a comma delimiter.
            whereClause += " OR "; // Add an OR seperator.
        }
        selectList += columns[i];
        whereClause += columns[i] + " = ?"; // Add the parameter stand in.
	}
	// Generate an SQL statement of all the columns to search from with parameters as to the values to search for.
	std::string statement =
        R"({ "sql": "SELECT ID, )" + selectList +
        R"( FROM PatronAccount WHERE )" + whereClause +
        R"(;", "params": [)" + data + R"(] })";

	std::cout << statement << std::endl;
	return { statement, 200 };
}

/**
 * @brief Generates a SQL statement for ading to the Admin table.
 * @details Assembles a statement using the columns in the selectList and whereClause as well as 
 * using data as parameters.
 * @param columns Takes a list of all the columns the caller wants to search with. 
 * @param data Takes the parameters for the SQL statement.
 * @return RequestResponse of the SQL statement and a status code 200 (Successful).
 */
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
            selectList += ", "; // Add a comma delimiter.
            whereClause += " OR "; // Add an OR seperator.
        }
        selectList += columns[i];
        whereClause += columns[i] + " = ?"; // Add the parameter stand in.
    }
	// Generate an SQL statement of all the columns to search from with parameters as to the values to search for.
    std::string statement =
        R"({ "sql": "SELECT ID, )" + selectList +
        R"( FROM AdminAccount WHERE )" + whereClause +
        R"(;", "params": [)" + data + R"(] })";

    std::cout << statement << std::endl;
    return { statement, 200 };
}

/**
 * @brief Generates a SQL statement for adding to the Meme table.
 * @details Adds data via parameters into the title, description, price, image, and createdByAdminID fields.
 * @param data Takes the parameters for the SQL statement.
 * @return RequestResponse of the SQL statement and a status code 200 (Successful).
 */
RequestResponse MemeTable::addToTable(const std::string& data)
{
	std::string statement = R"({ "sql": "INSERT INTO Meme (title, description, price, image, createdByAdminID) VALUES (?, ?, ?, ?, ?);", "params": [)" +
	data + R"(] })";
	return { statement, 200 };
}

/**
 * @brief Generates a SQL statement for searching the Meme table.
 * @details Gets all memes from the Meme table and returns them. 
 * @param columns Unused (must be received for interface compliance). 
 * @param data Unused (must be received for interface compliance). 
 * @return RequestResponse of the SQL statement and a status code 200 (Successful).
 */
RequestResponse MemeTable::searchTable(const std::vector<std::string>& columns, const std::string& data)
{
	std::string statement = R"({ "sql": "SELECT * FROM Meme;", "params": [] })";
    
	std::cout << statement << std::endl;
	return { statement, 200 };
}

/**
 * @brief Generates a SQL statement for adding to the Cart table.
 * @details Adds data via parameters into the memeID and patronID fields. 
 * @param data Takes the parameters for the SQL statement.
 * @return RequestResponse of the SQL statement and a status code 200 (Successful).
 */
RequestResponse ShoppingCartTable::addToTable(const std::string& data)
{
	std::string statement = R"({ "sql": "INSERT INTO Cart (memeID, patronID) VALUES (?, ?);", "params": [)" +
		data + R"(] })";
    
	std::cout << statement << std::endl;
	return { statement, 200 };
}

/**
 * @brief Generates a SQL statement for searching the Cart table.
 * @details Gets all meme data affiliated with the shopping cart. 
 * @param columns Unused (must be received for interface compliance). 
 * @param data Takes the parameters for the SQL statement.
 * @return RequestResponse of the SQL statement and a status code 200 (Successful).
 */
RequestResponse ShoppingCartTable::searchTable(const std::vector<std::string>& columns, const std::string& data)
{
	std::string statement = R"({ "sql": "SELECT Meme.* FROM Cart JOIN Meme ON Meme.ID = Cart.memeID WHERE Cart.patronID = ?;", "params": [)" +
    data + R"(] })";
    
	std::cout << statement << std::endl;
	return { statement, 200 };
}
