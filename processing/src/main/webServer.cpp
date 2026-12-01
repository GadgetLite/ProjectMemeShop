/**
 * @file webServer.cpp
 * @author Samuel Kalarash
 * @author Hayden Botine
 * @date 11/30/2026
 * @brief Handles creating, listening to ports, and interfacing with classes for the Web Server.
 * @details This file implements many ports, secure communication, and serves the frontend files
 * for the User via a Web Server which is tunneled through Cloudflare. 
 * This file also communicates with custom libraries for handling business logic and interfacing 
 * with the backend.
 */


#include "httplib.h" // Networking library
#include "datatypes.h" // Business logic and classes
#include <iostream>
#include <string>
#include <cstdlib>
#include <unordered_map>

// Forward declaration, header comment located at the implementation below main.
std::string getCookieValue(const httplib::Request& req, const std::string& name);

int main() 
{
	// Find API key within Linux environment variables.
	const char* env_key = std::getenv("GADGET_LITE_API_KEY");
	if (!env_key) 
	{
		std::cerr << "Error: GADGET_LITE_API_KEY environment variable is not set!" << std::endl;
		return 1;
	}
	
	// Create webserver.
	httplib::Server svr;
	// Set the mounting point for frontend file serving.
	svr.set_mount_point("/", "../../frontend/");

	const std::string allowed_origin = "http://localhost:8080";
	
	// Handle access control before routing user.
	svr.set_pre_routing_handler([&](const httplib::Request& req, httplib::Response& res) 
	{
    	res.set_header("Access-Control-Allow-Origin", allowed_origin); // Limit the web site origin to localhost:8080.
    	res.set_header("Access-Control-Allow-Credentials", "true"); // Allow cookies.
    	res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, PATCH, DELETE, OPTIONS"); // Limit method types.
    	res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization, X-User-Id"); // Limit header types.
    	res.set_header("Vary", "Origin");
		
		if (req.method == "OPTIONS") // If the method is options then ignore handling
        {
            return httplib::Server::HandlerResponse::Unhandled;
        }
		if (req.path == "/api/memes") // Only allow homepage population with proper credentials.
		{
        	std::string patronCookie = getCookieValue(req, "patron_id");
			std::string adminCookie = getCookieValue(req, "admin_id");
        	if (patronCookie.empty() && adminCookie.empty()) 
			{
            	res.status = 401; // Invalid credentials.
            	res.set_content(R"({"message":"Missing credentials"})", "application/json");
            	return httplib::Server::HandlerResponse::Handled;
        	}
    	}
		if (req.path == "/api/upload/file") // Only allow file uploads with proper admin credentials.
		{
			std::string adminCookie = getCookieValue(req, "admin_id");
        	if (adminCookie.empty()) 
			{
            	res.status = 401; // Invalid credentials.
            	res.set_content(R"({"message":"Missing credentials"})", "application/json");
            	return httplib::Server::HandlerResponse::Handled;
			}
		}
		// Only allow home page or cart access with proper patron credentials.
		if (req.path == "/home" || req.path == "/home/" || req.path == "/cart" || req.path == "/cart/")
		{
        	std::string patronCookie = getCookieValue(req, "patron_id");
        	if (patronCookie.empty()) 
			{
				res.set_redirect("/"); // Redirect to patron login page.
				return httplib::Server::HandlerResponse::Handled;
			}
		}
		// Only allow upload page and admin page access with proper admin credentials.
		if (req.path == "/upload" || req.path == "/upload/" || req.path == "/admin" || req.path == "/admin/")
		{
        	std::string adminCookie = getCookieValue(req, "admin_id");
        	if (adminCookie.empty()) 
			{
				res.set_redirect("/adminLog"); // Redirect to admin login page.
				return httplib::Server::HandlerResponse::Handled;
			}
		}
		return httplib::Server::HandlerResponse::Unhandled;
	});
	// Set default page status to no content if it doesn't exist.
	svr.Options(R"(.*)", [](const httplib::Request&, httplib::Response& res) {
    	res.status = 204; // No Content
	});
	// Generate a dictionary for admins and patrons where the key is there ID.
	std::unordered_map<int, Patron> activePatrons;
	std::unordered_map<int, Admin> activeAdmins;
	
	// Handles adding to a patron's cart.
	svr.Post("/api/addtocart", [&](const httplib::Request& req, httplib::Response& res) 
	{
		std::cout << "Received Add To Cart Request: " << req.body << std::endl;
		// Get patron's cookie from the browser.
		std::string patronCookie = getCookieValue(req, "patron_id");

		if (patronCookie == "") // If there is no cookie.
		{
			res.status = 401; // Invalid credentials.
			res.set_content(R"({"message":"Missing Patron Credentials"})", "text/plain");
			return;
		}
		// Get the patron's id from their cookie in integer form.
		int patronID = std::stoi(patronCookie);
		// Generate a cart object from the ShoppingCart class where the userID and patronID are the same.
		ShoppingCart cart(patronID, patronID);
		// Attempt to add to cart and generate response.
		RequestResponse cartRes = cart.addToCart(req.body);
		
		res.status = cartRes.code;
		res.set_content(cartRes.body, "application/json");
	});
	// Not implemented.
	svr.Post("/api/removefromcart", [&](const httplib::Request& req, httplib::Response& res) 
	{
		
	});
	// Handle both admin and patron logouts.
	svr.Post("/api/logout", [&](const httplib::Request& req, httplib::Response& res) 
	{
		std::cout << "Logging User Out" << std::endl;
		// Reset admin cookie and make them expire immediately.
		res.headers.emplace(
			"Set-Cookie",
			"admin_id=; Path=/; Max-Age=0; Expires=Thu, 01 Jan 1970 00:00:00 GMT; HttpOnly; SameSite=Lax"
		);
		// Reset patron's cookie and make them expire immediately.
		res.headers.emplace(
			"Set-Cookie",
			"patron_id=; Path=/; Max-Age=0; Expires=Thu, 01 Jan 1970 00:00:00 GMT; HttpOnly; SameSite=Lax"
		);

    	res.status = 200;
    	res.set_content(R"({"message":"Logged out"})", "application/json");
	});
	// Handle patron account logins.
	svr.Post("/api/login", [&](const httplib::Request& req, httplib::Response& res) 
	{
		std::cout << "Received login attempt: " << req.body << std::endl;
		// Extract form elements from the request JSON body.
		std::string username = extractJsonString(req.body, "username");
		std::string firstName = extractJsonString(req.body, "firstName");
		std::string lastName = extractJsonString(req.body, "lastName");
		std::string password = extractJsonString(req.body, "password");
		
		// Generate a patron object from the Patron class.
		Patron patron(username, password, firstName, lastName);
		// Attempt to login as the patron.
		RequestResponse loginRes = patron.login(); // Get response from login attempt.
		
		if (loginRes.code == 200) // If login succeeded.
		{
			std::cout << "Added new Patron Account to active users with ID: " << loginRes.body << std::endl;
			// Convert the patron's id into an integer from the login response body.
			int patronID = std::stoi(loginRes.body);
			// Add the patron to a dictionary where it's key is it's id.
			activePatrons[patronID] = patron;
			// Generate a cookie payload for the patron's credentials.
			std::string cookie =
				"patron_id=" + std::to_string(patronID) +
				"; Path=/; HttpOnly; SameSite=Lax";	
			// Create the patron's cookie credential on their web browser.
			res.set_header("Set-Cookie", cookie);
			res.set_content(R"({"message":"Success"})", "application/json");
		}
		else
		{
			std::cout << "Failed to add new Patron Account to active users: " << loginRes.body << " Code: " << loginRes.code << std::endl;
			res.set_content(loginRes.body, "application/json");
		}
		res.status = loginRes.code;
	});
	
	// Handle admin account logins.
	svr.Post("/api/login/admin", [&](const httplib::Request& req, httplib::Response& res) 
	{
		std::cout << "Received admin login attempt: " << req.body << std::endl;
		// Extract form elements from the request JSON body.
		std::string username = extractJsonString(req.body, "username");
		std::string firstName = extractJsonString(req.body, "firstName");
		std::string lastName = extractJsonString(req.body, "lastName");
		std::string password = extractJsonString(req.body, "password");
		
		// Generate an admin object from the Admin class.
		Admin admin(username, password, firstName, lastName);
		// Attempt to log the admin into their account.
		RequestResponse loginRes = admin.login(); // Get the response from the admin.
		
		if (loginRes.code == 200) // If the login succeeded.
		{
			std::cout << "Added new Admin Account to active users with ID: " << loginRes.body << std::endl;
			
			// Get the admin's id in integer form from the response.
			int adminID = std::stoi(loginRes.body);
			// Add the admin to the activeAdmins dictionary with it's ID as the key.
			activeAdmins[adminID] = admin;
			// Create a cookie payload for giving the admin their credentials.
			std::string cookie =
				"admin_id=" + std::to_string(adminID) +
				"; Path=/; HttpOnly; SameSite=Lax";	
			// Set the admin's web page cookie to the aforementioned.
			res.set_header("Set-Cookie", cookie);

			res.set_content(R"({"message":"Success"})", "application/json");
		}
		else
		{
			std::cout << "Failed to add new Patron Account to active users: " << loginRes.body << std::endl;
			res.set_content(loginRes.body, "application/json");
		}
		res.status = loginRes.code;
	});
	
	// Handle Patron account signups.
	svr.Post("/api/signup", [&](const httplib::Request& req, httplib::Response& res) 
	{
		std::cout << "Received signup attempt: " << req.body << std::endl;
		// Extract form elements from the request JSON body.
		std::string username = extractJsonString(req.body, "username");
		std::string password = extractJsonString(req.body, "password");
		std::string firstName = extractJsonString(req.body, "firstName");
		std::string lastName = extractJsonString(req.body, "lastName");

		// Generate a patron object from the Patron class.
		Patron patron(username, password, firstName, lastName);
		// Create a patron account.
		RequestResponse createRes = patron.create(); // Get response from account creation.

		// Set response content to patron's response.
		res.status = createRes.code;
		res.set_content(createRes.body, "application/json");
	});
	
	// Handle receiving file uploads as well as inputted meta data regarding associated data.
	svr.Post("/api/upload/file", [&](const httplib::Request& req, httplib::Response& res)
	{
		// Get the admin's cookie
		std::string adminID = getCookieValue(req, "admin_id");
		std::cout << "Cookie: " << adminID << std::endl;
		
		// Check if the admin cookie exists.
		if (adminID == "")
		{
			res.status = 401; // Missing credentials.
			res.set_content(R"({"message":"Missing Admin Credentials"})", "text/plain");
			return;
		}
		// If the form doesn't have the JSON or the file.
		if (!req.is_multipart_form_data()) {
			res.status = 400; // Improper input.
			res.set_content("Expected multipart/form-data", "text/plain");
			return;
		}
		
		// If the form was submitted with no file, throw error.
		if (!req.form.has_file("file")) 
		{
			res.status = 400; // Improper input.
			res.set_content("Missing file", "text/plain");
			return;
		}
		
		// Get file and its content.
		const auto file = req.form.get_file("file");
		// Get the different form inputs and make them into string variables.
		const std::string title = req.form.has_field("title") ? req.form.get_field("title") : "";
		const std::string price = req.form.has_field("price") ? req.form.get_field("price") : "";
		const std::string desc  = req.form.has_field("desc")  ? req.form.get_field("desc")  : "";

		std::cout << "Received file: " << file.filename
				  << " (" << file.content.size() << " bytes)\n"
				  << "title: " << title
				  << ", price: " << price
				  << ", desc: " << desc << std::endl;
		
		// Create a meme with the inputted title, description, price, filename, and the adminID in integer form.
		Meme meme(title, desc, std::stoi(price), file.filename, std::stoi(adminID));
		// Create an Admin object.
		Admin admin;
		
		// Add a meme's metadata to D1 and the file to R2.
		RequestResponse addMemeRes = admin.addMeme(meme, file.content);
		// Set content response to the Admin object response.
		res.status = addMemeRes.code;
		res.set_content(addMemeRes.body, "application/json");
	});

	svr.Get("/api/memes", [&](const httplib::Request& req, httplib::Response& res)
	{
		std::cout << "Received get all memes request" << std::endl;
		D1* d1 = D1::getDatabase(); // Interface with D1's singleton.

		// Search the meme table and receive its response.
		RequestResponse d1Res = d1->searchTable("Meme", {}, "");
		std::cout << "Returned successfully with Code: " << d1Res.code << std::endl;
		
		// Set the web content response based on D1's response.
		res.status = d1Res.code;
		res.set_content(d1Res.body, "application/json");
	});

	svr.Get(R"(/api/cart)", [&](const httplib::Request& req, httplib::Response& res)
	{
		std::cout << "Received Get Cart Request: " << req.body << std::endl;
		// Get the patron's id from the associated cookie.
		std::string patronCookie = getCookieValue(req, "patron_id");
		
		if (patronCookie == "") // Handle cookie not existing.
		{
			res.status = 401;
			res.set_content(R"({"message":"Missing Patron Credentials"})", "text/plain");
			return;
		}
		// Convert the patron's cookie into a integer.
		int patronID = std::stoi(patronCookie);
		// Create a ShoppingCart object.
		ShoppingCart cart(patronID, patronID);
		// Get the shopping cart's data.
		RequestResponse cartRes = cart.getCart();
		// Set the content to the response from the cart object.
		res.status = cartRes.code;
		res.set_content(cartRes.body, "application/json");
	});
	// Handle a get request for memes based on the inputted ID and generate a response.
	svr.Get(R"(/api/meme/(.*))", [&](const httplib::Request& req, httplib::Response& res)
	{
		// Get the key from the HTTP request.
		std::string key = req.matches[1];
		// Interface with the R2 singleton.
		R2* r2 = R2::getDatabase();
		// Search for the object associated with key in R2.
		RequestResponse r2Res = r2->searchObject(key); // Generate a response from R2.
		// If the status code is an error, provide R2's error.
    	if (r2Res.code < 200 || r2Res.code >= 300) 
		{
        	res.status = r2Res.code;
        	res.set_content(r2Res.body, "application/json");
        	return;
    	}
		// Set the content to the one found in R2.
    	res.status = 200;
    	res.set_content(r2Res.body, extractJsonString(r2Res.body, R"("etag")"));
	});
	std::cout << "Listening on port 8080..." << std::endl;
	// Cause the Web Server to listen on localhost:8080 until terminated.
	svr.listen("0.0.0.0", 8080);

	return 0;
}

/**
 * @brief Gets the browser cookie at the inputted web port/route from the inputted cookie name.
 * @param req - Current web port/route object provided by CPP-HTTPLIB.
 * @param name - Cookie name to search for.
 * @return string of the cookie's data if found, empty string otherwise.
 */
std::string getCookieValue(const httplib::Request& req, const std::string& name) 
{
    if (!req.has_header("Cookie")) return ""; // If the port/route doesn't have any cookies.
    std::string cookieHeader = req.get_header_value("Cookie"); // Get the cookie's value.

    std::string key = name + "=";
    size_t start = cookieHeader.find(key); // If a cookie exists with the inputted name.
    while (start != std::string::npos) // Analyze the cookie to find if it has valid data.
	{
        // Make sure the full cookie name was found.
        if (start == 0 || cookieHeader[start - 1] == ' ' || cookieHeader[start - 1] == ';') 
		{
			// Get the cookie's data/value within bounds.
            size_t valStart = start + key.size(); 
            size_t valEnd = cookieHeader.find(';', valStart);
			// Return the cookie's data/value.
            return cookieHeader.substr(valStart, valEnd == std::string::npos ? std::string::npos : valEnd - valStart);
        }
        start = cookieHeader.find(key, start + key.size()); // Find next cookie candidate if this one is invalud.
    }
	// Default is empty string meaning no valid cookie found.
    return "";
}
