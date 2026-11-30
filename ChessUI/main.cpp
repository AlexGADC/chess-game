#include "App.h"
#include "IGame.h"

#include <exception>
#include <iostream>

int main()
{
	try
	{
		// The UI knows the game only through the IGame interface from ChessLogic/API.
		App app(IGame::Produce());
		app.Run();
	}
	catch (const std::exception& exception)
	{
		std::cerr << "Fatal error: " << exception.what() << std::endl;
		return 1;
	}

	return 0;
}
