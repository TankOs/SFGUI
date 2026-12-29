#include <SFGUI/ListBox.hpp>
#include <SFGUI/Adjustment.hpp>
#include <SFGUI/Context.hpp>
#include <SFGUI/Engine.hpp>
#include <SFGUI/RenderQueue.hpp>
#include <SFGUI/Scrollbar.hpp>

#include <SFML/Graphics/Font.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>

namespace sfg {

// Signals.
Signal::SignalID ListBox::OnSelect = 0;

const ListBox::IndexType ListBox::NONE = -1;
static const sf::String EMPTY = "";
static const sf::Image EMPTY_IMAGE;

ListBox::ListBox() :
	m_vertical_scrollbar( Scrollbar::Create( Scrollbar::Orientation::VERTICAL ) ),
	m_highlighted_item( NONE ),
	m_first_displayed_item( 0 ),
	m_max_displayed_items_count( 0 ),
	m_selection_mode( SelectionMode::DEFAULT ),
	m_scrollbar_policy( ScrollbarPolicy::DEFAULT ),
	m_item_text_policy( ItemTextPolicy::DEFAULT )
{
	m_vertical_scrollbar->GetAdjustment()->GetSignal( Adjustment::OnChange ).Connect( [this] { HandleScrollbarChange(); } );
}

ListBox::Ptr ListBox::Create() {
	auto ptr = Ptr( new ListBox );
	ptr->Add( ptr->m_vertical_scrollbar );
	return ptr;
}

std::unique_ptr<RenderQueue> ListBox::InvalidateImpl() const {
	return Context::Get().GetEngine().CreateListBoxDrawable( std::dynamic_pointer_cast<const ListBox>( shared_from_this() ) );
}

sf::Vector2f ListBox::CalculateRequisition() {
	const auto& engine = Context::Get().GetEngine();
	auto padding = engine.GetProperty<float>( "Padding", shared_from_this() );
	auto border_width = engine.GetProperty<float>( "BorderWidth", shared_from_this() );
	const auto& font_name = engine.GetProperty<std::string>( "FontName", shared_from_this() );
	auto font_size = engine.GetProperty<unsigned int>( "FontSize", shared_from_this() );
	const auto& font = *Context::Get().GetEngine().GetResourceManager().GetFont( font_name );

	auto text_width = 0.f;

	if( m_item_text_policy == ItemTextPolicy::SHRINK ) {
		text_width = engine.GetTextStringMetrics( "...", font, font_size ).x;
	}
	else {
		for( const auto& item : m_items ) {
			text_width = std::max( text_width, engine.GetTextStringMetrics( item.text, font, font_size ).x );
		}
	}

	sf::Vector2f requisition(
		text_width + GetImageSpace() + 2.f * ( border_width + padding ),
		GetItemHeight() + 2.f * ( border_width + padding )
	);

	if( IsScrollbarVisible() ) {
		requisition.x += GetScrollbarWidth();
	}

	if( m_scrollbar_policy != ScrollbarPolicy::VERTICAL_NEVER ) {
		// Leave enough room for both steppers and the slider.
		requisition.y = std::max( requisition.y, 3.f * GetScrollbarWidth() + 2.f * border_width );
	}

	return requisition;
}

const std::string& ListBox::GetName() const {
	static const std::string name( "ListBox" );
	return name;
}

void ListBox::AppendItem( const sf::String& text, const sf::Image& image ) {
	InsertItem( GetItemsCount(), text, image );
}

void ListBox::InsertItem( IndexType index, const sf::String& text, const sf::Image& image ) {
	if( index < 0 || index > GetItemsCount() ) {
		return;
	}

	m_items.insert( m_items.begin() + index, Item{ text, image } );

	std::set<IndexType> selected_items;

	for( auto selected_index : m_selected_items ) {
		selected_items.insert( selected_index < index ? selected_index : selected_index + 1 );
	}

	m_selected_items = std::move( selected_items );

	UpdateLayout();
}

void ListBox::PrependItem( const sf::String& text, const sf::Image& image ) {
	InsertItem( 0, text, image );
}

void ListBox::ChangeItemText( IndexType index, const sf::String& text ) {
	if( !IsValidIndex( index ) ) {
		return;
	}

	m_items[static_cast<std::size_t>( index )].text = text;

	UpdateLayout();
}

void ListBox::ChangeItemImage( IndexType index, const sf::Image& image ) {
	if( !IsValidIndex( index ) ) {
		return;
	}

	m_items[static_cast<std::size_t>( index )].image = image;

	Invalidate();
}

void ListBox::RemoveItem( IndexType index ) {
	if( !IsValidIndex( index ) ) {
		return;
	}

	m_items.erase( m_items.begin() + index );
	m_selected_items.erase( index );

	std::set<IndexType> selected_items;

	for( auto selected_index : m_selected_items ) {
		selected_items.insert( selected_index < index ? selected_index : selected_index - 1 );
	}

	m_selected_items = std::move( selected_items );

	if( !IsValidIndex( m_highlighted_item ) ) {
		m_highlighted_item = NONE;
	}

	UpdateLayout();
}

void ListBox::Clear() {
	m_items.clear();
	m_selected_items.clear();
	m_highlighted_item = NONE;

	UpdateLayout();
}

ListBox::IndexType ListBox::GetItemsCount() const {
	return static_cast<IndexType>( m_items.size() );
}

const sf::String& ListBox::GetItemText( IndexType index ) const {
	if( !IsValidIndex( index ) ) {
		return EMPTY;
	}

	return m_items[static_cast<std::size_t>( index )].text;
}

const sf::String& ListBox::GetDisplayedItemText( IndexType index ) const {
	if( !IsValidIndex( index ) || m_item_text_policy != ItemTextPolicy::SHRINK ) {
		return GetItemText( index );
	}

	return m_displayed_items_texts[static_cast<std::size_t>( index )];
}

const sf::Image& ListBox::GetItemImage( IndexType index ) const {
	if( !IsValidIndex( index ) ) {
		return EMPTY_IMAGE;
	}

	return m_items[static_cast<std::size_t>( index )].image;
}

ListBox::IndexType ListBox::GetHighlightedItem() const {
	return m_highlighted_item;
}

void ListBox::SetSelection( IndexType index ) {
	SetSelection( { index } );
}

void ListBox::SetSelection( std::initializer_list<IndexType> indices ) {
	m_selected_items.clear();

	for( auto index : indices ) {
		AppendToSelection( index );
	}

	Invalidate();
}

void ListBox::AppendToSelection( IndexType index ) {
	if( !IsValidIndex( index ) || m_selection_mode == SelectionMode::NO_SELECTION ) {
		return;
	}

	if( m_selected_items.empty() || m_selection_mode == SelectionMode::MULTI_SELECTION ) {
		m_selected_items.insert( index );
		Invalidate();
	}
}

void ListBox::RemoveFromSelection( IndexType index ) {
	m_selected_items.erase( index );

	Invalidate();
}

void ListBox::ClearSelection() {
	m_selected_items.clear();

	Invalidate();
}

bool ListBox::IsItemSelected( IndexType index ) const {
	return m_selected_items.find( index ) != m_selected_items.end();
}

ListBox::IndexType ListBox::GetSelectedItemsCount() const {
	return static_cast<IndexType>( m_selected_items.size() );
}

ListBox::IndexType ListBox::GetSelectedItemIndex( IndexType index ) const {
	if( index < 0 || index >= GetSelectedItemsCount() ) {
		return NONE;
	}

	return *std::next( m_selected_items.begin(), index );
}

const sf::String& ListBox::GetSelectedItemText( IndexType index ) const {
	return GetItemText( GetSelectedItemIndex( index ) );
}

ListBox::IndexType ListBox::GetFirstDisplayedItemIndex() const {
	return m_first_displayed_item;
}

ListBox::IndexType ListBox::GetDisplayedItemsCount() const {
	return std::min( m_max_displayed_items_count, GetItemsCount() - m_first_displayed_item );
}

ListBox::IndexType ListBox::GetMaxDisplayedItemsCount() const {
	return m_max_displayed_items_count;
}

ListBox::SelectionMode ListBox::GetSelectionMode() const {
	return m_selection_mode;
}

void ListBox::SetSelectionMode( SelectionMode mode ) {
	m_selection_mode = mode;

	if( m_selection_mode == SelectionMode::NO_SELECTION ) {
		m_selected_items.clear();
	}
	else if( m_selection_mode == SelectionMode::SINGLE_SELECTION && m_selected_items.size() > 1 ) {
		m_selected_items.erase( std::next( m_selected_items.begin() ), m_selected_items.end() );
	}

	Invalidate();
}

ListBox::ScrollbarPolicy ListBox::GetScrollbarPolicy() const {
	return m_scrollbar_policy;
}

void ListBox::SetScrollbarPolicy( ScrollbarPolicy policy ) {
	m_scrollbar_policy = policy;

	UpdateLayout();
}

ListBox::ItemTextPolicy ListBox::GetItemTextPolicy() const {
	return m_item_text_policy;
}

void ListBox::SetItemTextPolicy( ItemTextPolicy policy ) {
	m_item_text_policy = policy;

	UpdateLayout();
}

const sf::Vector2f& ListBox::GetImagesSize() const {
	return m_images_size;
}

void ListBox::SetImagesSize( const sf::Vector2f& size ) {
	m_images_size = size;

	UpdateLayout();
}

float ListBox::GetItemHeight() const {
	const auto& font_name = Context::Get().GetEngine().GetProperty<std::string>( "FontName", shared_from_this() );
	auto font_size = Context::Get().GetEngine().GetProperty<unsigned int>( "FontSize", shared_from_this() );
	const auto& font = *Context::Get().GetEngine().GetResourceManager().GetFont( font_name );

	return std::max( Context::Get().GetEngine().GetFontLineHeight( font, font_size ), m_images_size.y );
}

void ListBox::Refresh() {
	UpdateLayout();

	Container::Refresh();
}

void ListBox::HandleMouseEnter( int /*x*/, int /*y*/ ) {
	SetState( State::PRELIGHT );
}

void ListBox::HandleMouseLeave( int /*x*/, int /*y*/ ) {
	SetState( State::NORMAL );
	SetHighlightedItem( NONE );
}

void ListBox::HandleMouseMoveEvent( int x, int y ) {
	if( IsMouseInWidget() ) {
		SetHighlightedItem( GetItemAt( x, y ) );
	}
}

void ListBox::HandleMouseButtonEvent( sf::Mouse::Button button, bool press, int x, int y ) {
	if( !press || button != sf::Mouse::Button::Left || !IsMouseInWidget() ) {
		return;
	}

	GrabFocus();

	auto clicked_item = GetItemAt( x, y );

	if( clicked_item == NONE || m_selection_mode == SelectionMode::NO_SELECTION ) {
		return;
	}

	auto toggle = m_selection_mode == SelectionMode::MULTI_SELECTION &&
		( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::LControl ) || sf::Keyboard::isKeyPressed( sf::Keyboard::Key::RControl ) );

	std::set<IndexType> selected_items;

	if( toggle ) {
		selected_items = m_selected_items;

		if( selected_items.erase( clicked_item ) == 0 ) {
			selected_items.insert( clicked_item );
		}
	}
	else {
		selected_items.insert( clicked_item );
	}

	if( selected_items == m_selected_items ) {
		return;
	}

	m_selected_items = std::move( selected_items );
	Invalidate();

	GetSignals().Emit( OnSelect );
}

void ListBox::HandleSizeChange() {
	UpdateDisplayedItems();
	UpdateScrollbar();
	UpdateDisplayedItemsText();

	Invalidate();
}

bool ListBox::HandleAdd( Widget::Ptr widget ) {
	// The internal scrollbar is the only allowed child.
	if( widget != m_vertical_scrollbar ) {
#if defined( SFGUI_DEBUG )
		std::cerr << "SFGUI warning: No widgets can be added to a ListBox.\n";
#endif

		return false;
	}

	return Container::HandleAdd( widget );
}

void ListBox::HandleRemove( Widget::Ptr /*widget*/ ) {
#if defined( SFGUI_DEBUG )
	std::cerr << "SFGUI warning: No widgets can be removed from a ListBox.\n";
#endif
}

bool ListBox::IsValidIndex( IndexType index ) const {
	return index >= 0 && index < GetItemsCount();
}

ListBox::IndexType ListBox::GetItemAt( int x, int y ) const {
	auto padding = Context::Get().GetEngine().GetProperty<float>( "Padding", shared_from_this() );
	auto border_width = Context::Get().GetEngine().GetProperty<float>( "BorderWidth", shared_from_this() );

	auto local_x = static_cast<float>( x ) - GetAllocation().position.x;
	auto local_y = static_cast<float>( y ) - GetAllocation().position.y - border_width;

	if( local_y < 0.f || ( IsScrollbarVisible() && local_x >= m_vertical_scrollbar->GetAllocation().position.x ) ) {
		return NONE;
	}

	auto displayed_index = static_cast<IndexType>( local_y / ( GetItemHeight() + 2.f * padding ) );

	return displayed_index < GetDisplayedItemsCount() ? m_first_displayed_item + displayed_index : NONE;
}

void ListBox::SetHighlightedItem( IndexType index ) {
	if( index == m_highlighted_item ) {
		return;
	}

	m_highlighted_item = index;

	Invalidate();
}

bool ListBox::IsScrollbarVisible() const {
	return m_scrollbar_policy == ScrollbarPolicy::VERTICAL_ALWAYS ||
		( m_scrollbar_policy == ScrollbarPolicy::VERTICAL_AUTOMATIC && m_max_displayed_items_count < GetItemsCount() );
}

float ListBox::GetScrollbarWidth() const {
	return Context::Get().GetEngine().GetProperty<float>( "ScrollbarWidth", shared_from_this() );
}

float ListBox::GetImageSpace() const {
	if( m_images_size == sf::Vector2f() ) {
		return 0.f;
	}

	return m_images_size.x + Context::Get().GetEngine().GetProperty<float>( "Padding", shared_from_this() );
}

void ListBox::UpdateLayout() {
	// The requisition depends on the scrollbar's visibility and thus on the displayed items.
	UpdateDisplayedItems();
	RequestResize();

	// The allocation doesn't necessarily change, so don't rely on it to trigger the update.
	HandleSizeChange();
}

void ListBox::UpdateDisplayedItems() {
	auto padding = Context::Get().GetEngine().GetProperty<float>( "Padding", shared_from_this() );
	auto border_width = Context::Get().GetEngine().GetProperty<float>( "BorderWidth", shared_from_this() );

	// The last item may be displayed without its bottom padding.
	auto available_height = std::max( GetAllocation().size.y - 2.f * border_width + padding, 0.f );

	m_max_displayed_items_count = static_cast<IndexType>( available_height / ( GetItemHeight() + 2.f * padding ) );
	m_first_displayed_item = std::clamp( m_first_displayed_item, 0, std::max( GetItemsCount() - m_max_displayed_items_count, 0 ) );
}

void ListBox::UpdateScrollbar() {
	auto border_width = Context::Get().GetEngine().GetProperty<float>( "BorderWidth", shared_from_this() );
	auto scrollbar_width = GetScrollbarWidth();

	m_vertical_scrollbar->GetAdjustment()->Configure(
		static_cast<float>( m_first_displayed_item ),
		0.f,
		static_cast<float>( std::max( GetItemsCount(), m_max_displayed_items_count ) ),
		1.f,
		static_cast<float>( m_max_displayed_items_count ),
		static_cast<float>( m_max_displayed_items_count )
	);

	m_vertical_scrollbar->SetAllocation(
		sf::FloatRect(
			{ GetAllocation().size.x - border_width - scrollbar_width, border_width },
			{ scrollbar_width, GetAllocation().size.y - 2.f * border_width }
		)
	);

	m_vertical_scrollbar->Show( IsScrollbarVisible() );
	m_vertical_scrollbar->Invalidate();
}

void ListBox::UpdateDisplayedItemsText() {
	m_displayed_items_texts.clear();

	if( m_item_text_policy != ItemTextPolicy::SHRINK ) {
		return;
	}

	const auto& engine = Context::Get().GetEngine();
	auto padding = engine.GetProperty<float>( "Padding", shared_from_this() );
	auto border_width = engine.GetProperty<float>( "BorderWidth", shared_from_this() );
	const auto& font_name = engine.GetProperty<std::string>( "FontName", shared_from_this() );
	auto font_size = engine.GetProperty<unsigned int>( "FontSize", shared_from_this() );
	const auto& font = *Context::Get().GetEngine().GetResourceManager().GetFont( font_name );

	auto max_width = GetAllocation().size.x - 2.f * ( border_width + padding ) - GetImageSpace() - ( IsScrollbarVisible() ? GetScrollbarWidth() : 0.f );

	for( const auto& item : m_items ) {
		auto text = item.text;

		if( engine.GetTextStringMetrics( text, font, font_size ).x > max_width ) {
			auto length = std::size_t( 0 );

			while( length < item.text.getSize() && engine.GetTextStringMetrics( item.text.substring( 0, length + 1 ) + "...", font, font_size ).x <= max_width ) {
				++length;
			}

			text = item.text.substring( 0, length ) + "...";
		}

		m_displayed_items_texts.push_back( text );
	}
}

void ListBox::HandleScrollbarChange() {
	m_first_displayed_item = static_cast<IndexType>( std::lround( m_vertical_scrollbar->GetAdjustment()->GetValue() ) );

	UpdateDisplayedItems();

	Invalidate();
}

}
