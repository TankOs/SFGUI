#pragma once

#include <SFGUI/Container.hpp>

#include <SFML/Graphics/Image.hpp>
#include <SFML/System/String.hpp>

#include <initializer_list>
#include <memory>
#include <set>
#include <vector>

namespace sfg {

class Scrollbar;

/** List box.
 */
class SFGUI_API ListBox : public Container {
	public:
		typedef std::shared_ptr<ListBox> Ptr; //!< Shared pointer.
		typedef std::shared_ptr<const ListBox> PtrConst; //!< Shared pointer.
		typedef int IndexType; //!< Type for item indices.

		static const IndexType NONE; //!< Value for specifying an invalid index/no item.

		/** Selection mode.
		 */
		enum class SelectionMode : char {
			NO_SELECTION, //!< Items can't be selected.
			SINGLE_SELECTION, //!< At most one item can be selected.
			MULTI_SELECTION, //!< Multiple items can be selected by holding Ctrl.
			DEFAULT = SINGLE_SELECTION
		};

		/** Scrollbar policy.
		 */
		enum class ScrollbarPolicy : char {
			VERTICAL_ALWAYS, //!< Always display vertical scrollbar.
			VERTICAL_AUTOMATIC, //!< Display vertical scrollbar only when needed.
			VERTICAL_NEVER, //!< Never display vertical scrollbar.
			DEFAULT = VERTICAL_AUTOMATIC
		};

		/** Item text policy.
		 */
		enum class ItemTextPolicy : char {
			RESIZE_LISTBOX, //!< Request enough width to fit the longest item text.
			SHRINK, //!< Shorten item texts that don't fit and append "..." to them.
			DEFAULT = RESIZE_LISTBOX
		};

		/** Create list box.
		 * @return List box.
		 */
		static Ptr Create();

		const std::string& GetName() const override;

		/** Append item.
		 * @param text Item text.
		 * @param image Item image, only displayed if an image size is set. See SetImagesSize().
		 */
		void AppendItem( const sf::String& text, const sf::Image& image = sf::Image() );

		/** Insert item.
		 * Does nothing if the index is not in the range [0, GetItemsCount()].
		 * @param index Index of the new item.
		 * @param text Item text.
		 * @param image Item image, only displayed if an image size is set. See SetImagesSize().
		 */
		void InsertItem( IndexType index, const sf::String& text, const sf::Image& image = sf::Image() );

		/** Prepend item.
		 * @param text Item text.
		 * @param image Item image, only displayed if an image size is set. See SetImagesSize().
		 */
		void PrependItem( const sf::String& text, const sf::Image& image = sf::Image() );

		/** Change item text.
		 * @param index Item index.
		 * @param text New item text.
		 */
		void ChangeItemText( IndexType index, const sf::String& text );

		/** Change item image.
		 * @param index Item index.
		 * @param image New item image.
		 */
		void ChangeItemImage( IndexType index, const sf::Image& image );

		/** Remove item.
		 * @param index Item index.
		 */
		void RemoveItem( IndexType index );

		/** Remove all items.
		 */
		void Clear();

		/** Get the number of items.
		 * @return Item count.
		 */
		IndexType GetItemsCount() const;

		/** Get item text.
		 * @param index Item index.
		 * @return Item text or empty if index is invalid.
		 */
		const sf::String& GetItemText( IndexType index ) const;

		/** Get item text as it is displayed.
		 * Differs from GetItemText() if the text got shortened due to ItemTextPolicy::SHRINK.
		 * @param index Item index.
		 * @return Displayed item text or empty if index is invalid.
		 */
		const sf::String& GetDisplayedItemText( IndexType index ) const;

		/** Get item image.
		 * @param index Item index.
		 * @return Item image or empty image if index is invalid.
		 */
		const sf::Image& GetItemImage( IndexType index ) const;

		/** Get highlighted item, i.e. the one below the mouse cursor.
		 * @return Highlighted item or NONE if none highlighted.
		 */
		IndexType GetHighlightedItem() const;

		/** Select a single item, replacing the current selection.
		 * @param index Item index or NONE to clear the selection.
		 */
		void SetSelection( IndexType index );

		/** Select items, replacing the current selection.
		 * Invalid indices are ignored. Only the first valid one is used with SelectionMode::SINGLE_SELECTION.
		 * @param indices Item indices.
		 */
		void SetSelection( std::initializer_list<IndexType> indices );

		/** Add item to the selection.
		 * With SelectionMode::SINGLE_SELECTION this does nothing if there's already a selected item.
		 * @param index Item index.
		 */
		void AppendToSelection( IndexType index );

		/** Remove item from the selection.
		 * @param index Item index.
		 */
		void RemoveFromSelection( IndexType index );

		/** Clear the selection.
		 */
		void ClearSelection();

		/** Check if an item is selected.
		 * @param index Item index.
		 * @return true if the item is selected.
		 */
		bool IsItemSelected( IndexType index ) const;

		/** Get the number of selected items.
		 * @return Selected item count.
		 */
		IndexType GetSelectedItemsCount() const;

		/** Get the item index of a selected item.
		 * @param index Index within the selection, in the range [0, GetSelectedItemsCount() - 1].
		 * @return Item index or NONE if index is invalid.
		 */
		IndexType GetSelectedItemIndex( IndexType index = 0 ) const;

		/** Get the text of a selected item.
		 * @param index Index within the selection, in the range [0, GetSelectedItemsCount() - 1].
		 * @return Item text or empty if index is invalid.
		 */
		const sf::String& GetSelectedItemText( IndexType index = 0 ) const;

		/** Get index of the first displayed item.
		 * @return Index of the first displayed item.
		 */
		IndexType GetFirstDisplayedItemIndex() const;

		/** Get the number of currently displayed items.
		 * @return Displayed item count.
		 */
		IndexType GetDisplayedItemsCount() const;

		/** Get the number of items that fit into the list box.
		 * @return Maximum displayed item count.
		 */
		IndexType GetMaxDisplayedItemsCount() const;

		/** Get selection mode.
		 * @return Selection mode.
		 */
		SelectionMode GetSelectionMode() const;

		/** Set selection mode.
		 * Selected items exceeding what the new mode allows are deselected.
		 * @param mode Selection mode.
		 */
		void SetSelectionMode( SelectionMode mode );

		/** Get scrollbar policy.
		 * @return Scrollbar policy.
		 */
		ScrollbarPolicy GetScrollbarPolicy() const;

		/** Set scrollbar policy.
		 * @param policy Scrollbar policy.
		 */
		void SetScrollbarPolicy( ScrollbarPolicy policy );

		/** Get item text policy.
		 * @return Item text policy.
		 */
		ItemTextPolicy GetItemTextPolicy() const;

		/** Set item text policy.
		 * @param policy Item text policy.
		 */
		void SetItemTextPolicy( ItemTextPolicy policy );

		/** Get the size item images are displayed with.
		 * @return Image size.
		 */
		const sf::Vector2f& GetImagesSize() const;

		/** Set the size item images are displayed with.
		 * Images are hidden with a size of (0, 0), which is the default.
		 * @param size Image size.
		 */
		void SetImagesSize( const sf::Vector2f& size );

		/** Get the height of an item without padding.
		 * @return Item height.
		 */
		float GetItemHeight() const;

		void Refresh() override;

		// Signals.
		static Signal::SignalID OnSelect; //!< Fired when the user changes the selection.

	protected:
		/** Ctor.
		 */
		ListBox();

		std::unique_ptr<RenderQueue> InvalidateImpl() const override;
		sf::Vector2f CalculateRequisition() override;

	private:
		struct Item {
			sf::String text;
			sf::Image image;
		};

		void HandleMouseEnter( int x, int y ) override;
		void HandleMouseLeave( int x, int y ) override;
		void HandleMouseMoveEvent( int x, int y ) override;
		void HandleMouseButtonEvent( sf::Mouse::Button button, bool press, int x, int y ) override;
		void HandleSizeChange() override;
		bool HandleAdd( Widget::Ptr widget ) override;
		void HandleRemove( Widget::Ptr widget ) override;

		bool IsValidIndex( IndexType index ) const;
		IndexType GetItemAt( int x, int y ) const;
		void SetHighlightedItem( IndexType index );

		bool IsScrollbarVisible() const;
		float GetScrollbarWidth() const;
		float GetImageSpace() const;

		void UpdateLayout();
		void UpdateDisplayedItems();
		void UpdateScrollbar();
		void UpdateDisplayedItemsText();

		void HandleScrollbarChange();

		std::vector<Item> m_items;
		std::vector<sf::String> m_displayed_items_texts;
		std::set<IndexType> m_selected_items;

		std::shared_ptr<Scrollbar> m_vertical_scrollbar;

		sf::Vector2f m_images_size;

		IndexType m_highlighted_item;
		IndexType m_first_displayed_item;
		IndexType m_max_displayed_items_count;

		SelectionMode m_selection_mode;
		ScrollbarPolicy m_scrollbar_policy;
		ItemTextPolicy m_item_text_policy;
};

}
