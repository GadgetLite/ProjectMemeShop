#ifndef DATATYPES_H
#define DATATYPES_H

#include <string>
#include <mutex>
#include <vector>

std::string extractJsonString(const std::string& json, const std::string& key);

struct RequestResponse
{
	std::string body = "";
	int code = 0;
};

class Meme
{
	private:
		int memeID_;
		std::string title_;
		std::string description_;
		int price_;
		std::string image_;
		int createdByAdminID_;
	public:
		Meme(std::string title, std::string description, int price, std::string image, int createdByAdminID) :
		title_(title), description_(description), price_(price), image_(image), createdByAdminID_(createdByAdminID) {};
		std::string stringify();
		std::string getImage() { return this->image_; };
};

class ShoppingCart
{
	private:
		int cartID_;
		int patronID_;
		std::vector<int> memeIDs_;
	public:
		ShoppingCart(int cartID, int patronID) : cartID_(cartID), patronID_(patronID) {};
		RequestResponse getCart();
		RequestResponse addToCart(std::string memeID);
		RequestResponse removeFromCart(int memeID);
};

class User
{
	protected:
		std::string username_;
		std::string password_;
		std::string firstName_;
		std::string lastName_;
	public:
		User(std::string username, std::string password, std::string firstName, std::string lastName) :
		username_(username), password_(password), firstName_(firstName), lastName_(lastName) {};
		User() {};
		virtual RequestResponse login() = 0;
		virtual ~User() = default;
};

class Admin : public User
{
	using User::User;
	private:
		int adminID_;
	public:
		RequestResponse login() override;
		RequestResponse addMeme(Meme meme, const std::string& data);
};

class Patron : public User
{
	using User::User;
	private:
		int patronID_;
		ShoppingCart* cart_;
	public:
		RequestResponse login() override;
		RequestResponse create();
};

class D1
{
	private:
		std::mutex mtx;
		D1() {};
		~D1() {};
	public:
		RequestResponse addToTable(const std::string& table, const std::string& data);
		RequestResponse searchTable(const std::string& table, const std::vector<std::string>& columns, const std::string& data);
		static D1* getDatabase();
		D1(const D1&) = delete;
		D1& operator=(const D1&) = delete;
};

class R2
{
	private:
		std::mutex mtx;
		R2() {};
		~R2() {};
	public:
		RequestResponse addObject(const std::string& key, const std::string& data);
		RequestResponse removeObject(const std::string& key);
		RequestResponse searchObject(const std::string& key);
		static R2* getDatabase();
		R2(const R2&) = delete;
		R2& operator=(const R2&) = delete;
};

struct AddToTable
{
	virtual RequestResponse addToTable(const std::string& data) = 0;
	virtual ~AddToTable() = default;
};

struct SearchTable
{
	virtual RequestResponse searchTable(const std::vector<std::string>& columns, const std::string& data) = 0;
	virtual ~SearchTable() = default;
};

struct RemoveFromTable
{
	virtual RequestResponse removeFromTable(const std::string& primaryKey) = 0;
	virtual ~RemoveFromTable() = default;
};

struct PatronTable : public AddToTable, public SearchTable
{
	RequestResponse addToTable(const std::string& data) override;
	RequestResponse searchTable(const std::vector<std::string>& columns, const std::string& data) override;
};

struct AdminTable : public SearchTable
{
	RequestResponse searchTable(const std::vector<std::string>& columns, const std::string& data) override;
};

struct MemeTable : public AddToTable, public SearchTable
{
	RequestResponse addToTable(const std::string& data) override;
	RequestResponse searchTable(const std::vector<std::string>& columns, const std::string& data) override;
};

struct ShoppingCartTable : public AddToTable, public SearchTable
{
	RequestResponse addToTable(const std::string& data) override;
	RequestResponse searchTable(const std::vector<std::string>& columns, const std::string& data) override;
};
#endif
