#include <SFGUI/Engines/BREW.hpp>
#include <SFGUI/Renderer.hpp>
#include <SFGUI/ListBox.hpp>
#include <SFGUI/RenderQueue.hpp>

#include <SFML/Graphics/Text.hpp>

#include <algorithm>

namespace sfg {
namespace eng {

std::unique_ptr<RenderQueue> BREW::CreateListBoxDrawable( std::shared_ptr<const ListBox> listbox ) const {
	auto border_color = GetProperty<sf::Color>( "BorderColor", listbox );
	auto border_color_shift = GetProperty<int>( "BorderColorShift", listbox );
	auto background_color = GetProperty<sf::Color>( "BackgroundColor", listbox );
	auto highlighted_color = GetProperty<sf::Color>( "HighlightedColor", listbox );
	auto selected_color = GetProperty<sf::Color>( "SelectedColor", listbox );
	auto color = GetProperty<sf::Color>( "Color", listbox );
	auto padding = GetProperty<float>( "Padding", listbox );
	auto border_width = GetProperty<float>( "BorderWidth", listbox );
	const auto& font_name = GetProperty<std::string>( "FontName", listbox );
	auto font_size = GetProperty<unsigned int>( "FontSize", listbox );
	const auto& font = GetResourceManager().GetFont( font_name );
	auto line_height = GetFontLineHeight( *font, font_size );

	std::unique_ptr<RenderQueue> queue( new RenderQueue );

	// Pane.
	queue->Add(
		Renderer::Get().CreatePane(
			sf::Vector2f( 0.f, 0.f ),
			listbox->GetAllocation().size,
			border_width,
			background_color,
			border_color,
			-border_color_shift
		)
	);

	// Items.
	const auto& images_size = listbox->GetImagesSize();
	auto show_images = images_size != sf::Vector2f();
	auto item_height = listbox->GetItemHeight() + 2.f * padding;
	auto first_item = listbox->GetFirstDisplayedItemIndex();

	sf::Vector2f item_position( border_width, border_width );

	for( auto item_index = first_item; item_index < first_item + listbox->GetDisplayedItemsCount(); ++item_index ) {
		auto selected = listbox->IsItemSelected( item_index );

		if( selected || item_index == listbox->GetHighlightedItem() ) {
			// The bottom padding of the last item might be cut off.
			auto visible_height = std::min( item_height, listbox->GetAllocation().size.y - border_width - item_position.y );

			queue->Add(
				Renderer::Get().CreateRect(
					sf::FloatRect( item_position, { listbox->GetAllocation().size.x - 2.f * border_width, visible_height } ),
					selected ? selected_color : highlighted_color
				)
			);
		}

		auto text_x = item_position.x + padding;

		if( show_images ) {
			const auto& image = listbox->GetItemImage( item_index );

			if( image.getSize() != sf::Vector2u() ) {
				queue->Add(
					Renderer::Get().CreateSprite(
						sf::FloatRect( { text_x, item_position.y + ( item_height - images_size.y ) / 2.f }, images_size ),
						Renderer::Get().LoadTexture( image )
					)
				);
			}

			text_x += images_size.x + padding;
		}

		sf::Text text( *font, listbox->GetDisplayedItemText( item_index ), font_size );
		text.setPosition( { text_x, item_position.y + ( item_height - line_height ) / 2.f } );
		text.setFillColor( color );
		queue->Add( Renderer::Get().CreateText( text ) );

		item_position.y += item_height;
	}

	return queue;
}

}
}
