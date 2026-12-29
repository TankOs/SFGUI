// Always include the necessary header files.
// Including SFGUI/Widgets.hpp includes everything
// you can possibly need automatically.
#include <SFGUI/SFGUI.hpp>
#include <SFGUI/Widgets.hpp>

#include <SFML/Graphics.hpp>

int main() {
	// Create the main SFML window
	sf::RenderWindow app_window( sf::VideoMode( { 800, 600 } ), "SFGUI List Box Example", sf::Style::Titlebar | sf::Style::Close );
	app_window.setVerticalSyncEnabled( true );

	// We have to do this because we don't use SFML to draw.
	app_window.resetGLStates();

	// Create an SFGUI. This is required before doing anything with SFGUI.
	sfg::SFGUI sfgui;

	sf::Image add_image;
	sf::Image delete_image;

	if( !add_image.loadFromFile( "data/add.png" ) || !delete_image.loadFromFile( "data/delete.png" ) ) {
		return EXIT_FAILURE;
	}

	// By default a list box requests enough width to fit its longest item.
	auto resize_list_box = sfg::ListBox::Create();
	resize_list_box->AppendItem( "This is the first item" );
	resize_list_box->AppendItem( "Second item" );
	resize_list_box->AppendItem( "Third item which is a bit larger" );
	resize_list_box->AppendItem( "Fourth item" );
	resize_list_box->SetRequisition( sf::Vector2f( 0.f, 150.f ) );

	auto resize_window = sfg::Window::Create();
	resize_window->SetTitle( "Resize list box" );
	resize_window->SetPosition( sf::Vector2f( 50.f, 50.f ) );
	resize_window->Add( resize_list_box );

	// It can also shorten texts that don't fit. Items can have an image, for
	// which we need to specify the size.
	auto shrink_list_box = sfg::ListBox::Create();
	shrink_list_box->SetItemTextPolicy( sfg::ListBox::ItemTextPolicy::SHRINK );
	shrink_list_box->SetImagesSize( sf::Vector2f( 16.f, 16.f ) );
	shrink_list_box->AppendItem( "Item with an image and a long text", add_image );
	shrink_list_box->AppendItem( "Another image", delete_image );
	shrink_list_box->AppendItem( "Item without an image but a long text" );
	shrink_list_box->AppendItem( "Fourth item" );
	shrink_list_box->AppendItem( "Fifth item" );
	shrink_list_box->AppendItem( "Sixth item" );
	shrink_list_box->AppendItem( "Seventh item" );
	shrink_list_box->SetRequisition( sf::Vector2f( 180.f, 150.f ) );

	auto shrink_window = sfg::Window::Create();
	shrink_window->SetTitle( "Shrink texts" );
	shrink_window->SetPosition( sf::Vector2f( 450.f, 50.f ) );
	shrink_window->Add( shrink_list_box );

	// Hold Ctrl to select multiple items in this one.
	auto multi_list_box = sfg::ListBox::Create();
	multi_list_box->SetSelectionMode( sfg::ListBox::SelectionMode::MULTI_SELECTION );
	multi_list_box->AppendItem( "First item" );
	multi_list_box->AppendItem( "Second item" );
	multi_list_box->AppendItem( "Third item" );
	multi_list_box->AppendItem( "Fourth item" );
	multi_list_box->SetSelection( { 1, 3 } );
	multi_list_box->SetRequisition( sf::Vector2f( 200.f, 150.f ) );

	auto selection_label = sfg::Label::Create( "Selected items: 2" );
	auto add_button = sfg::Button::Create( "Add item" );
	auto remove_button = sfg::Button::Create( "Remove selected items" );

	auto update_label = [&] {
		selection_label->SetText( "Selected items: " + std::to_string( multi_list_box->GetSelectedItemsCount() ) );
	};

	multi_list_box->GetSignal( sfg::ListBox::OnSelect ).Connect( update_label );

	add_button->GetSignal( sfg::Widget::OnLeftClick ).Connect( [&] {
		static int counter( 0 );

		multi_list_box->AppendItem( "Added item " + std::to_string( counter ) );

		++counter;
	} );

	remove_button->GetSignal( sfg::Widget::OnLeftClick ).Connect( [&] {
		while( multi_list_box->GetSelectedItemsCount() > 0 ) {
			multi_list_box->RemoveItem( multi_list_box->GetSelectedItemIndex() );
		}

		update_label();
	} );

	auto button_box = sfg::Box::Create( sfg::Box::Orientation::HORIZONTAL, 5.f );
	button_box->Pack( add_button );
	button_box->Pack( remove_button );

	auto box = sfg::Box::Create( sfg::Box::Orientation::VERTICAL, 5.f );
	box->Pack( multi_list_box );
	box->Pack( selection_label, false );
	box->Pack( button_box, false );

	auto multi_window = sfg::Window::Create();
	multi_window->SetTitle( "Multiple selection" );
	multi_window->SetPosition( sf::Vector2f( 50.f, 300.f ) );
	multi_window->Add( box );

	sfg::Desktop desktop;
	desktop.Add( resize_window );
	desktop.Add( shrink_window );
	desktop.Add( multi_window );

	sf::Clock clock;

	// Start the game loop
	while ( app_window.isOpen() ) {
		// Process events
		while ( const std::optional event = app_window.pollEvent() ) {
			// Handle events
			desktop.HandleEvent( *event );

			// Close window : exit
			if ( event->is<sf::Event::Closed>() ) {
				return EXIT_SUCCESS;
			}
		}

		// Update the GUI
		desktop.Update( clock.restart().asSeconds() );

		// Clear screen
		app_window.clear();

		// Draw the GUI
		sfgui.Display( app_window );

		// Update the window
		app_window.display();
	}

	return EXIT_SUCCESS;
}
