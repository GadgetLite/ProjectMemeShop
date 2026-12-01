/**
 * @file datatypes.h 
 * @author Samuel Kalarash
 * @date 11/30/2026
 * @brief Handles class definitions for all classes used with the project for interfacing and business logic.
 */

#ifndef DATATYPES_H
#define DATATYPES_H

#include <string>
#include <mutex>
#include <vector>

/**
 * @brief Takes a JSON in string format and a key and returns the data at that key.
 * @param json - String formatted JSON.
 * @param key - A potential key found within the JSON document.
 * @return string of the data at the key, empty string otherwise.
 */
std::string extractJsonString(const std::string& json, const std::string& key);

/**
 * @struct RequestResponse
 * @brief Acts as an interface for the class communication and data transfer to frontend.
 */
struct RequestResponse
{
	std::string body = ""; // HTTP body.
	int code = 0; // HTTP status code.
};

/**
 * @class Meme
 * @brief Acts as an interface for creating memes.
 * @details Allows for getting attributes in a comma seperated string.
 */
class Meme
{
	private:
		int memeID_; // Primary key of the SQL Meme table.
		std::string title_; // Title of the meme.
		std::string description_; // Description of the meme.
		int price_; // Price of the meme in USD.
		std::string image_; // Image file name/key for the meme.
		int createdByAdminID_; // Foreign key of the admin who created the meme.
	public:
		// A constructor that defines the attributes except memeID_.
		Meme(std::string title, std::string description, int price, std::string image, int createdByAdminID) :
		title_(title), description_(description), price_(price), image_(image), createdByAdminID_(createdByAdminID) {};
		// Handles converting all attributes into a comma seperated string.
		std::string stringify();
		// Returns the image file name/key for the meme.
		std::string getImage() { return this->image_; };
};

/**
 * @class ShoppingCart
 * @brief Acts as an interface for adding memes to a cart and getting all the values.
 * @details Interfaces directly with D1 when necessary.
 */
class ShoppingCart
{
	private:
		int cartID_; // Primary key of the SQL Cart table.
		int patronID_; // Foreign Key of the patron who owns the cart.
		std::vector<int> memeIDs_;
	public:
		// A contructor that initializes the Cart's and Patron's id.
		ShoppingCart(int cartID, int patronID) : cartID_(cartID), patronID_(patronID) {};
		// Get a JSON response from D1 of the meme data from the cart.
		RequestResponse getCart();
		// Add a meme to the patron's cart.
		RequestResponse addToCart(std::string memeID);
		RequestResponse removeFromCart(int memeID); // Not implemented
};
/**
 * @class User
 * @brief A parent class to user types who stores user data.
 */
class User
{
	protected: // Only shared by children classes.
		std::string username_;
		std::string password_;
		std::string firstName_;
		std::string lastName_;
	public:
		User(std::string username, std::string password, std::string firstName, std::string lastName) :
		username_(username), password_(password), firstName_(firstName), lastName_(lastName) {};
		User() {};
		virtual RequestResponse login() = 0; // Make children define login.
		virtual ~User() = default; // Create a default destructor for polymorphism to not freak out.
};

/**
 * @class Admin
 * @brief Inherrits from user, allows for adding memes to the homepage and defines login.
 */
class Admin : public User
{
	using User::User; // Uses the Parent's constructors and destructors.
	private:
		int adminID_;
	public:
		// Allows for logging into the admin's account.
		RequestResponse login() override;
		// Allows for adding a meme's meta data to D1 and it's file data to R2.
		RequestResponse addMeme(Meme meme, const std::string& data);
};

/**
 * @class Patron
 * @brief Inherrits from user, allows for logging in and creating an account.
 */
class Patron : public User
{
	using User::User; // Inherrits parent constructors and destructors.
	private:
		int patronID_;
		ShoppingCart* cart_; // Shopping cart object.
	public:
		// Implements the login feature from parent and allows for logging into the User's account.
		RequestResponse login() override; 
		// Allows for creating a patron account.
		RequestResponse create();
};

/**
 * @class D1
 * @brief Interfaces with Cloudflare's SQL Database, D1.
 * @details Is a singleton class and allows for adding and searching tables.
 */
class D1
{
	private:
		std::mutex mtx; // Thread safety.
		D1() {}; // Hide singleton constructor.
		~D1() {}; // Hide singleton destructor.
	public:
		// Allows for adding to any table found in Cloudflare's D1.
		RequestResponse addToTable(const std::string& table, const std::string& data);
		// Allows for searching any table found in Cloudflare's D1/
		RequestResponse searchTable(const std::string& table, const std::vector<std::string>& columns, const std::string& data);
		static D1* getDatabase(); // Defines the singleton as a global variable.
		D1(const D1&) = delete; // Removes moving semantics for singleton safety and preservation.
		D1& operator=(const D1&) = delete; // Removes copy semantics for singleton safety and preservation.
};

/**
 * @class R2
 * @brief Interfaces with Cloudflare's No-SQL Database R2.
 * @details Is a singleton class and allows for adding, searching, and removing objects/files.
 */
class R2
{
	private:
		std::mutex mtx; // Thread safety.
		R2() {}; // Hide singleton constructor.
		~R2() {}; // Hide singleton destructor.
	public:
		// Allows for adding files/objects to Cloudflare's R2.
		RequestResponse addObject(const std::string& key, const std::string& data);
		// Allows for removing files/objects from Cloudflare's R2.
		RequestResponse removeObject(const std::string& key);
		// Allows for searching files/objects from Cloudflare's R2.
		RequestResponse searchObject(const std::string& key);
		static R2* getDatabase(); // Defines the singleton as a global variable.
		R2(const R2&) = delete; // Removes moving semantics for singleton safety and preservation.
		R2& operator=(const R2&) = delete; // Removes copy semantics for singleton safety and preservation.
};

/**
 * @struct AddToTable
 * @brief Acts as a strategy pattern interface for making SQL statements for adding a record to a table.
 */
struct AddToTable
{
	// Allows for creating an SQL statement to add a record to a table.
	virtual RequestResponse addToTable(const std::string& data) = 0;
	virtual ~AddToTable() = default; // Defines a default destructor so that polymorphic behavior can function.
};

/**
 * @struct SearchTable
 * @brief Acts as a strategy pattern interface for making SQL statements for searching a table for a record.
 */
struct SearchTable
{
	// Allows for creating an SQL statement to search for a record in a table.
	virtual RequestResponse searchTable(const std::vector<std::string>& columns, const std::string& data) = 0;
	virtual ~SearchTable() = default; // Defines a default destructor so that polymorphic behavior can function.
};

/**
 * @struct RemoveFromTable
 * @brief Acts as a strategy pattern interface for making SQL statements for removing a record from a table.
 */
struct RemoveFromTable
{
	// Allows for creating an SQL statement to remove a record from a table.
	virtual RequestResponse removeFromTable(const std::string& primaryKey) = 0;
	virtual ~RemoveFromTable() = default; // Defines a default destructor so that polymorphic behavior can function.
};
/**
 * @struct PatronTable
 * @details Implements the AddToTable and SearchTable interfaces for the PatronAccount table in D1.
 */
struct PatronTable : public AddToTable, public SearchTable
{
	// Allows for adding records to the PatronAccount table.
	RequestResponse addToTable(const std::string& data) override;
	// Allows for searching for records in the PatronAccount table.
	RequestResponse searchTable(const std::vector<std::string>& columns, const std::string& data) override;
};

/**
 * @struct AdminTable
 * @details Implements the SearchTable interfaces for the AdminAccount table in D1.
 */
struct AdminTable : public SearchTable
{
	// Allows for searching for records in the AdminAccount table.
	RequestResponse searchTable(const std::vector<std::string>& columns, const std::string& data) override;
};

/**
 * @struct PatronTable
 * @details Implements the AddToTable and SearchTable interfaces for the Meme table in D1.
 */
struct MemeTable : public AddToTable, public SearchTable
{
	// Allows for adding a record to the Meme table.
	RequestResponse addToTable(const std::string& data) override;
	// Allows for searching for a record in the Meme table. 
	RequestResponse searchTable(const std::vector<std::string>& columns, const std::string& data) override;
};

/**
 * @struct PatronTable
 * @details Implements the AddToTable and SearchTable interfaces for the Cart table in D1.
 */
struct ShoppingCartTable : public AddToTable, public SearchTable
{
	// Allows for adding a record to the Cart table.
	RequestResponse addToTable(const std::string& data) override;
	// Allows for searching for records in the Cart table.
	RequestResponse searchTable(const std::vector<std::string>& columns, const std::string& data) override;
};
#endif
