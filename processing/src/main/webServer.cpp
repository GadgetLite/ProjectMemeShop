#include "httplib.h"
#include "datatypes.h"
#include <iostream>
#include <string>
#include <cstdlib>
#include <unordered_map>

std::string getCookieValue(const httplib::Request& req, const std::string& name);

int main() 
{
	const char* env_key = std::getenv("GADGET_LITE_API_KEY");
	if (!env_key) 
	{
		std::cerr << "Error: GADGET_LITE_API_KEY environment variable is not set!" << std::endl;
		return 1;
	}

	httplib::Server svr;
	svr.set_mount_point("/", "../../frontend/");

	const std::string allowed_origin = "http://localhost:8080";

	svr.set_pre_routing_handler([&](const httplib::Request& req, httplib::Response& res) 
	{
    	res.set_header("Access-Control-Allow-Origin", allowed_origin);
    	res.set_header("Access-Control-Allow-Credentials", "true");
    	res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, PATCH, DELETE, OPTIONS");
    	res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization, X-User-Id");
    	res.set_header("Vary", "Origin");
		
		if (req.method == "OPTIONS")
        {
            return httplib::Server::HandlerResponse::Unhandled;
        }
		if (req.path == "/api/memes") 
		{
        	std::string patronCookie = getCookieValue(req, "patron_id");
			std::string adminCookie = getCookieValue(req, "admin_id");
        	if (patronCookie.empty() && adminCookie.empty()) 
			{
            	res.status = 401;
            	res.set_content(R"({"message":"Missing credentials"})", "application/json");
            	return httplib::Server::HandlerResponse::Handled;
        	}
    	}
		if (req.path == "/api/upload/file")
		{
			std::string adminCookie = getCookieValue(req, "admin_id");
        	if (adminCookie.empty()) 
			{
            	res.status = 401;
            	res.set_content(R"({"message":"Missing credentials"})", "application/json");
            	return httplib::Server::HandlerResponse::Handled;
			}
		}
		if (req.path == "/home" || req.path == "/home/" || req.path == "/cart" || req.path == "/cart/")
		{
        	std::string patronCookie = getCookieValue(req, "patron_id");
        	if (patronCookie.empty()) 
			{
				res.set_redirect("/");
				return httplib::Server::HandlerResponse::Handled;
			}
		}
		if (req.path == "/upload" || req.path == "/upload/" || req.path == "/admin" || req.path == "/admin/")
		{
        	std::string adminCookie = getCookieValue(req, "admin_id");
        	if (adminCookie.empty()) 
			{
				res.set_redirect("/adminLog");
				return httplib::Server::HandlerResponse::Handled;
			}
		}
		return httplib::Server::HandlerResponse::Unhandled;
	});

	svr.Options(R"(.*)", [](const httplib::Request&, httplib::Response& res) {
    	res.status = 204; // No Content
	});

	std::unordered_map<int, Patron> activePatrons;
	std::unordered_map<int, Admin> activeAdmins;
	
	svr.Post("/api/addtocart", [&](const httplib::Request& req, httplib::Response& res) 
	{
		std::cout << "Received Add To Cart Request: " << req.body << std::endl;
		std::string patronCookie = getCookieValue(req, "patron_id");

		if (patronCookie == "")
		{
			res.status = 401;
			res.set_content(R"({"message":"Missing Patron Credentials"})", "text/plain");
			return;
		}
		int patronID = std::stoi(patronCookie);
		ShoppingCart cart(patronID, patronID);
		RequestResponse cartRes = cart.addToCart(req.body);
		
		res.status = cartRes.code;
		res.set_content(cartRes.body, "application/json");
	});
	svr.Post("/api/removefromcart", [&](const httplib::Request& req, httplib::Response& res) 
	{
		
	});
	svr.Post("/api/logout", [&](const httplib::Request& req, httplib::Response& res) 
	{
		std::cout << "Logging User Out" << std::endl;
		res.headers.emplace(
			"Set-Cookie",
			"admin_id=; Path=/; Max-Age=0; Expires=Thu, 01 Jan 1970 00:00:00 GMT; HttpOnly; SameSite=Lax"
		);
		res.headers.emplace(
			"Set-Cookie",
			"patron_id=; Path=/; Max-Age=0; Expires=Thu, 01 Jan 1970 00:00:00 GMT; HttpOnly; SameSite=Lax"
		);

    	res.status = 200;
    	res.set_content(R"({"message":"Logged out"})", "application/json");
	});

	svr.Post("/api/login", [&](const httplib::Request& req, httplib::Response& res) 
	{
		std::cout << "Received login attempt: " << req.body << std::endl;
		std::string username = extractJsonString(req.body, "username");
		std::string firstName = extractJsonString(req.body, "firstName");
		std::string lastName = extractJsonString(req.body, "lastName");
		std::string password = extractJsonString(req.body, "password");
		
		Patron patron(username, password, firstName, lastName);
		RequestResponse loginRes = patron.login();
		
		if (loginRes.code == 200)
		{
			std::cout << "Added new Patron Account to active users with ID: " << loginRes.body << std::endl;
		
			int patronID = std::stoi(loginRes.body);
			activePatrons[patronID] = patron;
			std::string cookie =
				"patron_id=" + std::to_string(patronID) +
				"; Path=/; HttpOnly; SameSite=Lax";	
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

	svr.Post("/api/login/admin", [&](const httplib::Request& req, httplib::Response& res) 
	{
		std::cout << "Received admin login attempt: " << req.body << std::endl;
		std::string username = extractJsonString(req.body, "username");
		std::string firstName = extractJsonString(req.body, "firstName");
		std::string lastName = extractJsonString(req.body, "lastName");
		std::string password = extractJsonString(req.body, "password");
		
		Admin admin(username, password, firstName, lastName);
		RequestResponse loginRes = admin.login();
		
		if (loginRes.code == 200)
		{
			std::cout << "Added new Admin Account to active users with ID: " << loginRes.body << std::endl;
		
			int adminID = std::stoi(loginRes.body);
			activeAdmins[adminID] = admin;
			std::string cookie =
				"admin_id=" + std::to_string(adminID) +
				"; Path=/; HttpOnly; SameSite=Lax";	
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

	svr.Post("/api/signup", [&](const httplib::Request& req, httplib::Response& res) 
	{
		std::cout << "Received signup attempt: " << req.body << std::endl;
		std::string username = extractJsonString(req.body, "username");
		std::string password = extractJsonString(req.body, "password");
		std::string firstName = extractJsonString(req.body, "firstName");
		std::string lastName = extractJsonString(req.body, "lastName");

		Patron patron(username, password, firstName, lastName);
		RequestResponse createRes = patron.create();
		
		res.status = createRes.code;
		res.set_content(createRes.body, "application/json");
	});

	svr.Post("/api/upload/file", [&](const httplib::Request& req, httplib::Response& res)
	{
		std::string adminID = getCookieValue(req, "admin_id");
		std::cout << "Cookie: " << adminID << std::endl;
		if (adminID == "")
		{
			res.status = 401;
			res.set_content(R"({"message":"Missing Admin Credentials"})", "text/plain");
			return;
		}
		if (!req.is_multipart_form_data()) {
			res.status = 400;
			res.set_content("Expected multipart/form-data", "text/plain");
			return;
		}

		if (!req.form.has_file("file")) {
			res.status = 400;
			res.set_content("Missing file", "text/plain");
			return;
		}

		const auto file = req.form.get_file("file");
		const std::string title = req.form.has_field("title") ? req.form.get_field("title") : "";
		const std::string price = req.form.has_field("price") ? req.form.get_field("price") : "";
		const std::string desc  = req.form.has_field("desc")  ? req.form.get_field("desc")  : "";

		std::cout << "Received file: " << file.filename
				  << " (" << file.content.size() << " bytes)\n"
				  << "title: " << title
				  << ", price: " << price
				  << ", desc: " << desc << std::endl;

		Meme meme(title, desc, std::stoi(price), file.filename, std::stoi(adminID));
		Admin admin;

		RequestResponse addMemeRes = admin.addMeme(meme, file.content);
		res.status = addMemeRes.code;
		res.set_content(addMemeRes.body, "application/json");
	});

	svr.Get("/api/memes", [&](const httplib::Request& req, httplib::Response& res)
	{
		std::cout << "Received get all memes request" << std::endl;
		D1* d1 = D1::getDatabase();

		RequestResponse d1Res = d1->searchTable("Meme", {}, "");
		std::cout << "Returned successfully with Code: " << d1Res.code << std::endl;
		
		
		res.status = d1Res.code;
		res.set_content(d1Res.body, "application/json");
	});

	svr.Get(R"(/api/cart)", [&](const httplib::Request& req, httplib::Response& res)
	{
		std::cout << "Received Get Cart Request: " << req.body << std::endl;
		std::string patronCookie = getCookieValue(req, "patron_id");

		if (patronCookie == "")
		{
			res.status = 401;
			res.set_content(R"({"message":"Missing Patron Credentials"})", "text/plain");
			return;
		}
		int patronID = std::stoi(patronCookie);
		ShoppingCart cart(patronID, patronID);
		RequestResponse cartRes = cart.getCart();
		
		res.status = cartRes.code;
		res.set_content(cartRes.body, "application/json");
	});
	svr.Get(R"(/api/meme/(.*))", [&](const httplib::Request& req, httplib::Response& res)
	{
		std::string key = req.matches[1];
		R2* r2 = R2::getDatabase();
		RequestResponse r2Res = r2->searchObject(key); 
    	if (r2Res.code < 200 || r2Res.code >= 300) 
		{
        	res.status = r2Res.code;
        	res.set_content(r2Res.body, "application/json");
        	return;
    	}

    	res.status = 200;
    	res.set_content(r2Res.body, extractJsonString(r2Res.body, R"("etag")"));
	});
	std::cout << "Listening on port 8080..." << std::endl;
	svr.listen("0.0.0.0", 8080);

	return 0;
}

std::string getCookieValue(const httplib::Request& req, const std::string& name) 
{
    if (!req.has_header("Cookie")) return "";
    std::string cookieHeader = req.get_header_value("Cookie");

    std::string key = name + "=";
    size_t start = cookieHeader.find(key);
    while (start != std::string::npos) {
        // Ensure we matched a full cookie name, not a suffix like "other_patron_id="
        if (start == 0 || cookieHeader[start - 1] == ' ' || cookieHeader[start - 1] == ';') {
            size_t valStart = start + key.size();
            size_t valEnd = cookieHeader.find(';', valStart);
            return cookieHeader.substr(valStart, valEnd == std::string::npos ? std::string::npos : valEnd - valStart);
        }
        start = cookieHeader.find(key, start + key.size());
    }
    return "";
}
