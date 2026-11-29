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
		virtual RequestResponse login() = 0;
		virtual RequestResponse create() = 0;
		virtual ~User() = default;
};

class Admin : public User
{
	using User::User;
	private:
		int adminID_;
	public:
		RequestResponse login() override {return { "", 404 };};
		RequestResponse create() override {return { "", 404 };};
//		RequestResponse addMeme(Meme meme);
//		RequestResponse removeMeme(int memeID);
};

class Patron : public User
{
	using User::User;
	private:
		int patronID_;
//		ShoppingCart cart_;
//		PurchaseHistory history_;
	public:
		RequestResponse login() override;
		RequestResponse create() override;
//		RequestResponse getCart();
//		RequestResponse getHistory();
//		RequestResponse purchaseMeme();
};

class D1
{
	private:
		std::mutex mtx;
		D1() {};
		~D1() {};
	public:
		RequestResponse addToTable(const std::string& table, const std::string& data);
		//RequestResponse removeFromTable(std::string table, std::string paramaters);
		RequestResponse searchTable(const std::string& table, const std::vector<std::string>& columns, const std::string& data);
		static D1* getDatabase();
		D1(const D1&) = delete;
		D1& operator=(const D1&) = delete;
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

struct PatronTable : public AddToTable, public SearchTable, public RemoveFromTable
{
	RequestResponse addToTable(const std::string& data) override;
	RequestResponse searchTable(const std::vector<std::string>& columns, const std::string& data) override;
	RequestResponse removeFromTable(const std::string& primaryKey) override;
};

#endif
