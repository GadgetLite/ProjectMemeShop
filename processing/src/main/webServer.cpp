#include "httplib.h"
#include "datatypes.h"
#include <iostream>
#include <string>
#include <cstdlib>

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
	
	svr.Post("/api/login", [&](const httplib::Request& req, httplib::Response& res) 
	{
		std::cout << "Received login attempt: " << req.body << std::endl;
		std::string username = extractJsonString(req.body, "username");
		std::string firstName = extractJsonString(req.body, "firstName");
		std::string lastName = extractJsonString(req.body, "lastName");
		std::string password = extractJsonString(req.body, "password");
		
		Patron patron(username, password, firstName, lastName);
		RequestResponse loginRes = patron.login();

		res.status = loginRes.code;
		res.set_content(loginRes.body, "application/json");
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

		res.status = 200;
		res.set_content("Uploaded", "text/plain");
	});

	std::cout << "Listening on port 8080..." << std::endl;
	svr.listen("0.0.0.0", 8080);

	return 0;
}
