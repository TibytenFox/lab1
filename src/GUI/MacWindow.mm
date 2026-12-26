#import <AppKit/AppKit.h>
#include "FileBrowser.hpp"
#include <algorithm>

namespace {
// Внутри окна передаём только путь в VFS. Файлы из Finder приходят как file URL.
NSPasteboardType const virtualEntryType = @"lab1.vfs.virtual-entry";

NSString* text(const std::string& value) {
	return [NSString stringWithUTF8String:value.c_str()];
}
std::string str(NSString* value) {
	return value ? value.UTF8String : "";
}

NSImage* symbol(NSString* name, CGFloat size = 15) {
	NSImage* image = [NSImage imageWithSystemSymbolName:name accessibilityDescription:nil];
	return [image imageWithSymbolConfiguration:
		[NSImageSymbolConfiguration configurationWithPointSize:size weight:NSFontWeightMedium]];
}

NSImage* coloredSymbol(NSString* name, CGFloat size, NSColor* color) {
	auto* config = [NSImageSymbolConfiguration configurationWithPaletteColors:@[color]];
	return [symbol(name, size) imageWithSymbolConfiguration:config];
}

NSImage* fileIcon(NSString* path) {
	NSString* ext = path.pathExtension.lowercaseString;
	if ([@[@"jpg", @"png", @"gif", @"jpeg", @"webp", @"heic"] containsObject:ext])
		return coloredSymbol(@"photo.fill", 18, NSColor.systemTealColor);
	if ([@[@"cpp", @"hpp", @"c", @"h", @"py", @"js", @"mm"] containsObject:ext])
		return coloredSymbol(@"chevron.left.forwardslash.chevron.right", 15, NSColor.systemPurpleColor);
	if ([ext isEqual:@"pdf"]) return coloredSymbol(@"doc.richtext.fill", 17, NSColor.systemRedColor);
	return coloredSymbol(@"doc.text.fill", 17, NSColor.systemGrayColor);
}

NSTextField* label(NSString* title, CGFloat size, NSFontWeight weight = NSFontWeightRegular) {
	auto* field = [NSTextField labelWithString:title];
	field.font = [NSFont systemFontOfSize:size weight:weight];
	field.lineBreakMode = NSLineBreakByTruncatingTail;
	return field;
}

void place(NSView* parent, NSView* child, NSRect frame, NSAutoresizingMaskOptions mask = NSViewNotSizable) {
	child.frame = frame;
	child.autoresizingMask = mask;
	[parent addSubview:child];
}

void line(NSView* view, NSRect frame, NSAutoresizingMaskOptions mask) {
	auto* box = [NSBox new];
	box.boxType = NSBoxSeparator;
	place(view, box, frame, mask);
}

NSMenuItem* command(NSMenu* menu, NSString* name, id target, SEL action, NSString* key = @"",
                    NSEventModifierFlags modifiers = NSEventModifierFlagCommand) {
	auto* item = [menu addItemWithTitle:name action:action keyEquivalent:key];
	item.target = target;
	item.keyEquivalentModifierMask = modifiers;
	return item;
}

NSMenu* submenu(NSMenu* bar, NSString* name) {
	auto* item = [bar addItemWithTitle:name action:nil keyEquivalent:@""];
	item.submenu = [[NSMenu alloc] initWithTitle:name];
	return item.submenu;
}

NSTextField* input(NSString* placeholder, NSString* value = @"") {
	auto* field = [NSTextField textFieldWithString:value];
	field.placeholderString = placeholder;
	field.bezelStyle = NSTextFieldRoundedBezel;
	field.lineBreakMode = NSLineBreakByTruncatingMiddle;
	return field;
}

NSAlert* dialog(NSString* title, NSString* description, NSString* action) {
	auto* alert = [NSAlert new];
	alert.icon = coloredSymbol(@"folder.fill",48,NSColor.systemCyanColor);
	alert.messageText = title;
	alert.informativeText = description;
	[alert addButtonWithTitle:action];
	[alert addButtonWithTitle:@"Отмена"];
	return alert;
}

void showError(NSString* message) {
	auto* alert = [NSAlert new];
	alert.icon = coloredSymbol(@"exclamationmark.triangle.fill",44,NSColor.systemOrangeColor);
	alert.messageText = @"Операция не выполнена";
	alert.informativeText = message;
	[alert addButtonWithTitle:@"OK"];
	[alert runModal];
}

constexpr CGFloat width = 1000, height = 620, side = 210, top = 60, bottom = 38;
constexpr CGFloat body = width - side;
constexpr auto right = NSViewMinXMargin;
constexpr auto upper = NSViewMinYMargin;
constexpr auto stretch = NSViewWidthSizable;
constexpr auto fill = NSViewWidthSizable | NSViewHeightSizable;
}

@interface FilePane : NSView
@end
@implementation FilePane
- (void)drawRect:(NSRect)rect {
	[NSColor.textBackgroundColor setFill];
	NSRectFill(self.bounds);
}
@end

@interface FolderButton : NSButton
@property(copy) NSString* path;
@end
@implementation FolderButton
@end

@interface FolderList : NSView
@end
@implementation FolderList
- (BOOL)isFlipped { return YES; }
@end

@interface BrowserWindow : NSObject <NSApplicationDelegate, NSWindowDelegate, NSTableViewDataSource,
                                   NSTableViewDelegate, NSSearchFieldDelegate, NSMenuItemValidation,
                                   NSDraggingDestination> {
	FileBrowser* browser;
	FileBrowser::Listing listing;
	NSWindow* window;
	NSScrollView *sidebar, *tableScroll, *pathScroll;
	NSTableView* table;
	NSTextField *title, *counter, *emptyTitle, *emptyHint;
	NSView* empty;
	NSImageView* emptyIcon;
	NSButton *back, *forward, *up, *create, *attach;
	NSSearchField* search;
	NSTextField *sourceField, *aliasField;
	NSMenu* actions;
	BOOL ascending;
}
@end

@implementation BrowserWindow
- (instancetype)initWithBrowser:(FileBrowser*)model {
	if ((self = [super init])) {
		browser = model;
		ascending = YES;
	}
	return self;
}

- (void)buildMenus {
	auto* bar = [NSMenu new];
	auto* app = submenu(bar, @"VFS");
	command(app, @"Скрыть VFS", NSApp, @selector(hide:), @"h");
	command(app, @"Завершить VFS", NSApp, @selector(terminate:), @"q");

	auto* file = submenu(bar, @"Файл");
	auto* edit = submenu(bar, @"Правка");
	command(edit, @"Отменить", nil, @selector(undo:), @"z");
	command(edit, @"Вырезать", nil, @selector(cut:), @"x");
	command(edit, @"Копировать", nil, @selector(copy:), @"c");
	command(edit, @"Вставить", nil, @selector(paste:), @"v");
	command(edit, @"Выбрать всё", nil, @selector(selectAll:), @"a");
	command(edit, @"Найти файл", self, @selector(focusSearch:), @"f");

	auto* go = submenu(bar, @"Переход");
	command(go, @"Назад", self, @selector(goBack:), @"[");
	command(go, @"Вперёд", self, @selector(goForward:), @"]");
	command(go, @"На уровень выше", self, @selector(goUp:), @"\uF700");
	command(go, @"Мой диск", self, @selector(goHome:), @"h",
	        NSEventModifierFlagCommand | NSEventModifierFlagShift);

	actions = [NSMenu new];
	for (NSMenu* menu in @[file, actions]) {
		command(menu, @"Новая папка…", self, @selector(newFolder:), @"n",
		        NSEventModifierFlagCommand | NSEventModifierFlagShift);
		command(menu, @"Привязать файл…", self, @selector(linkFile:), @"o");
		[menu addItem:[NSMenuItem separatorItem]];
		command(menu, @"Открыть", self, @selector(openItem:), @"\uF701");
		command(menu, @"Показать в папке", self, @selector(locate:));
		command(menu, @"Показать оригинал в Finder", self, @selector(reveal:), @"r");
		command(menu, @"Скопировать путь", self, @selector(copyPath:), @"c",
		        NSEventModifierFlagCommand | NSEventModifierFlagOption);
		[menu addItem:[NSMenuItem separatorItem]];
		command(menu, @"Переименовать…", self, @selector(renameItem:), @"\r", 0);
		command(menu, @"Переместить…", self, @selector(moveItem:));
		command(menu, @"Удалить из VFS…", self, @selector(deleteItem:), @"\x7f");
	}
	command(file, @"Закрыть окно", window, @selector(performClose:), @"w");
	NSApp.mainMenu = bar;
}

- (NSButton*)tool:(NSString*)icon hint:(NSString*)hint action:(SEL)action {
	auto* button = [NSButton buttonWithImage:symbol(icon) target:self action:action];
	button.toolTip = hint;
	button.accessibilityLabel = hint;
	button.bordered = NO;
	button.contentTintColor = NSColor.labelColor;
	button.showsBorderOnlyWhileMouseInside = YES;
	return button;
}

- (void)buildToolbar:(NSView*)view {
	back = [self tool:@"chevron.left" hint:@"Назад  ⌘[" action:@selector(goBack:)];
	forward = [self tool:@"chevron.right" hint:@"Вперёд  ⌘]" action:@selector(goForward:)];
	up = [self tool:@"arrow.up" hint:@"На уровень выше  ⌘↑" action:@selector(goUp:)];
	place(view, back, NSMakeRect(10, height-46, 30, 32), upper);
	place(view, forward, NSMakeRect(40, height-46, 30, 32), upper);
	place(view, up, NSMakeRect(74, height-46, 30, 32), upper);

	title = label(@"", 17, NSFontWeightSemibold);
	place(view, title, NSMakeRect(115, height-42, body-449, 24), stretch | upper);
	auto* folder = [self tool:@"folder.badge.plus" hint:@"Новая папка  ⇧⌘N" action:@selector(newFolder:)];
	auto* link = [self tool:@"paperclip" hint:@"Привязать файл  ⌘O" action:@selector(linkFile:)];
	auto* more = [self tool:@"ellipsis.circle" hint:@"Действия" action:@selector(more:)];
	place(view, folder, NSMakeRect(body-330, height-46, 36, 32), upper | right);
	place(view, link, NSMakeRect(body-292, height-46, 36, 32), upper | right);
	place(view, more, NSMakeRect(body-254, height-46, 36, 32), upper | right);
	search = [NSSearchField new];
	search.placeholderString = @"Поиск файлов";
	search.delegate = self;
	place(view, search, NSMakeRect(body-204, height-44, 186, 28), right | upper);
	line(view, NSMakeRect(0,height-top,body,1), stretch | upper);
}

- (void)buildSidebar:(NSView*)view {
	auto* panel = [NSVisualEffectView new];
	panel.material = NSVisualEffectMaterialSidebar;
	panel.blendingMode = NSVisualEffectBlendingModeBehindWindow;
	place(view, panel, NSMakeRect(0,0,side,height), NSViewHeightSizable);
	auto* heading = label(@"Папки", 12, NSFontWeightSemibold);
	heading.textColor = NSColor.secondaryLabelColor;
	place(panel, heading, NSMakeRect(19,height-77,160,20), upper);
	sidebar = [NSScrollView new];
	sidebar.drawsBackground = NO;
	sidebar.hasVerticalScroller = YES;
	sidebar.autohidesScrollers = YES;
	place(panel, sidebar, NSMakeRect(0,65,side-1,height-145), NSViewHeightSizable);
	line(panel, NSMakeRect(15,61,side-30,1), NSViewNotSizable);
	auto* disk = [NSImageView imageViewWithImage:symbol(@"externaldrive", 19)];
	disk.contentTintColor = NSColor.secondaryLabelColor;
	place(panel, disk, NSMakeRect(16,18,26,26));
	place(panel, label(@"Виртуальный диск",12,NSFontWeightMedium), NSMakeRect(48,30,156,18));
	auto* note = label(@"До закрытия окна",11);
	note.textColor = NSColor.secondaryLabelColor;
	place(panel, note, NSMakeRect(48,14,156,16));
	line(view, NSMakeRect(side-1,0,1,height), NSViewHeightSizable);
}

- (void)buildList:(NSView*)view {
	tableScroll = [NSScrollView new];
	tableScroll.hasVerticalScroller = YES;
	tableScroll.autohidesScrollers = YES;
	table = [NSTableView new];
	table.rowHeight = 34;
	table.intercellSpacing = NSMakeSize(10,2);
	table.usesAlternatingRowBackgroundColors = YES;
	table.allowsColumnReordering = NO;
	table.columnAutoresizingStyle = NSTableViewLastColumnOnlyAutoresizingStyle;
	table.style = NSTableViewStyleFullWidth;
	for (NSString* key in @[@"Имя", @"Тип", @"Источник"]) {
		auto* column = [[NSTableColumn alloc] initWithIdentifier:key];
		column.title = key;
		column.width = [key isEqual:@"Тип"] ? 100 : 295;
		column.minWidth = [key isEqual:@"Тип"] ? 80 : 130;
		[table addTableColumn:column];
	}
	table.target = self;
	table.doubleAction = @selector(openItem:);
	table.delegate = self;
	table.dataSource = self;
	table.menu = actions;
	[table registerForDraggedTypes:@[virtualEntryType]];
	[table setDraggingSourceOperationMask:NSDragOperationMove forLocal:YES];
	[table setDraggingSourceOperationMask:NSDragOperationNone forLocal:NO];
	tableScroll.documentView = table;
	tableScroll.hasHorizontalScroller = YES;
	place(view, tableScroll, NSMakeRect(0,bottom,body,height-top-bottom), fill);
	[table sizeToFit];

	empty = [NSView new];
	place(view, empty, NSMakeRect((body-470)/2,(height-240)/2,470,220),
	      NSViewMinXMargin | NSViewMaxXMargin | NSViewMinYMargin | NSViewMaxYMargin);
	emptyIcon = [NSImageView new];
	emptyIcon.imageScaling = NSImageScaleProportionallyUpOrDown;
	place(empty, emptyIcon, NSMakeRect(185,124,100,96));
	emptyTitle = label(@"",21,NSFontWeightSemibold);
	emptyTitle.alignment = NSTextAlignmentCenter;
	place(empty, emptyTitle, NSMakeRect(0,88,470,28));
	emptyHint = label(@"",13);
	emptyHint.alignment = NSTextAlignmentCenter;
	emptyHint.textColor = NSColor.secondaryLabelColor;
	place(empty, emptyHint, NSMakeRect(0,61,470,21));
	create = [NSButton buttonWithTitle:@"Новая папка" target:self action:@selector(newFolder:)];
	create.image = coloredSymbol(@"folder.badge.plus",13,NSColor.controlAccentColor);
	create.imagePosition = NSImageLeft;
	attach = [NSButton buttonWithTitle:@"Привязать файл" target:self action:@selector(linkFile:)];
	attach.image = coloredSymbol(@"paperclip",13,NSColor.controlAccentColor);
	attach.imagePosition = NSImageLeft;
	place(empty, create, NSMakeRect(83,8,138,34));
	place(empty, attach, NSMakeRect(223,8,164,34));

	line(view, NSMakeRect(0,bottom-1,body,1), stretch);
	pathScroll = [NSScrollView new];
	pathScroll.drawsBackground = NO;
	place(view, pathScroll, NSMakeRect(12,4,body-160,30),stretch);
	counter = label(@"",12);
	counter.alignment = NSTextAlignmentRight;
	counter.textColor = NSColor.secondaryLabelColor;
	place(view, counter, NSMakeRect(body-148,9,130,19),right);
}

- (void)applicationDidFinishLaunching:(NSNotification*)notification {
	auto style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskResizable
	           | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskFullSizeContentView;
	window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,width,height)
	                                    styleMask:style backing:NSBackingStoreBuffered defer:NO];
	window.minSize = NSMakeSize(810,450);
	window.titleVisibility = NSWindowTitleHidden;
	window.titlebarAppearsTransparent = YES;
	window.movableByWindowBackground = YES;
	window.releasedWhenClosed = NO;
	window.delegate = self;
	[window registerForDraggedTypes:@[NSPasteboardTypeFileURL]];
	[self buildMenus];
	NSView* view = window.contentView;
	[self buildSidebar:view];
	auto* main = [FilePane new];
	place(view, main, NSMakeRect(side,0,body,height), fill);
	[self buildToolbar:main];
	[self buildList:main];
	[self refresh];
	[window center];
	[window makeKeyAndOrderFront:nil];
	[window makeFirstResponder:nil];
	[NSApp activateIgnoringOtherApps:YES];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app { return YES; }

- (FolderButton*)folderButton:(NSString*)path title:(NSString*)name {
	auto* button = [FolderButton buttonWithTitle:name target:self action:@selector(goFolder:)];
	button.path = path;
	button.toolTip = path;
	button.bordered = NO;
	button.alignment = NSTextAlignmentLeft;
	button.lineBreakMode = NSLineBreakByTruncatingMiddle;
	button.imagePosition = NSImageLeft;
	button.image = coloredSymbol([path isEqual:@"/"] ? @"externaldrive" : @"folder", 15, NSColor.controlAccentColor);
	return button;
}

- (void)refreshFolders {
	auto* list = [FolderList new];
	const auto current = browser->path();
	CGFloat y = 0;
	NSRect selected = NSZeroRect;
	browser->folders([&](const std::string& path) {
		const bool root = path == "/";
		auto* row = [NSView new];
		place(list, row, NSMakeRect(10,y,side-22,32));
		if (current == path) {
			row.wantsLayer = YES;
			row.layer.cornerRadius = 6;
			row.layer.backgroundColor = [NSColor.controlAccentColor colorWithAlphaComponent:0.16].CGColor;
			selected = row.frame;
		}
		auto* button = [self folderButton:text(path)
		                           title:root ? @" Мой диск" : [@" " stringByAppendingString:text(FileBrowser::name(path))]];
		const auto depth = root ? 0 : std::count(path.begin(),path.end(),'/');
		const CGFloat inset = 9 + std::min<CGFloat>(depth, 5)*12;
		button.font = [NSFont systemFontOfSize:13 weight:current == path ? NSFontWeightSemibold : NSFontWeightRegular];
		place(row, button, NSMakeRect(inset,0,side-inset-28,32));
		y += 34;
	});
	list.frame = NSMakeRect(0,0,side-1,y);
	sidebar.documentView = list;
	[list scrollRectToVisible:selected];
}

- (void)refreshPath {
	auto* bar = [NSView new];
	CGFloat x = 0;
	NSString* path = @"";
	for (NSString* part in [text(browser->path()) componentsSeparatedByString:@"/"]) {
		if (part.length == 0 && path.length) continue;
		if (path.length) {
			auto* arrow = [NSImageView imageViewWithImage:symbol(@"chevron.right",10)];
			arrow.contentTintColor = NSColor.tertiaryLabelColor;
			place(bar,arrow,NSMakeRect(x,7,18,16));
			x += 20;
		}
		path = part.length ? [path stringByAppendingPathComponent:part] : @"/";
		auto* button = [self folderButton:path title:part.length ? [@" " stringByAppendingString:part] : @" /"];
		button.font = [NSFont systemFontOfSize:12];
		[button sizeToFit];
		const CGFloat w = std::min<CGFloat>(button.frame.size.width+8,260);
		place(bar,button,NSMakeRect(x,0,w,30));
		x += w;
	}
	bar.frame = NSMakeRect(0,0,x,30);
	pathScroll.documentView = bar;
	[bar scrollPoint:NSMakePoint(std::max<CGFloat>(0,x-pathScroll.contentSize.width),0)];
}

- (void)sortRows {
	if (listing.count > 1) {
		std::sort(listing.entries.get(), listing.entries.get()+listing.count,
			[&](const FileSystemEntry& a, const FileSystemEntry& b) {
				if (a.type != b.type) return a.type == EntryType::Directory;
				auto order = [text(FileBrowser::name(a.name)) localizedStandardCompare:text(FileBrowser::name(b.name))];
				if (order == NSOrderedSame) order = [text(a.name) compare:text(b.name)];
				return order == (ascending ? NSOrderedAscending : NSOrderedDescending);
			});
	}
	[table setIndicatorImage:symbol(ascending ? @"chevron.up" : @"chevron.down",10)
	            inTableColumn:table.tableColumns.firstObject];
	[table deselectAll:nil];
	[table reloadData];
}

- (BOOL)searching { return search.stringValue.length != 0; }

- (void)refreshList {
	NSString* query = search.stringValue;
	if (self.searching) {
		listing = browser->search([&](const std::string& file) {
			return [text(file) localizedCaseInsensitiveContainsString:query];
		});
	} else {
		listing = browser->contents();
	}
	NSString* directory = text(browser->path());
	title.stringValue = self.searching ? @"Поиск на диске" :
		([directory isEqual:@"/"] ? @"Мой диск" : directory.lastPathComponent);
	title.toolTip = directory;
	window.title = title.stringValue;
	table.tableColumns.lastObject.title = self.searching ? @"Папка" : @"Источник";
	counter.stringValue = [NSString stringWithFormat:self.searching ? @"Найдено: %zu" : @"Объектов: %zu", listing.count];
	empty.hidden = listing.count != 0;
	tableScroll.hidden = !empty.hidden;
	create.hidden = attach.hidden = self.searching;
	emptyIcon.image = self.searching ? symbol(@"magnifyingglass",60) : coloredSymbol(@"folder.fill",78,NSColor.systemCyanColor);
	emptyIcon.contentTintColor = self.searching ? NSColor.secondaryLabelColor : NSColor.systemCyanColor;
	emptyTitle.stringValue = self.searching ? @"Файлы не найдены" : @"Папка пуста";
	emptyHint.stringValue = self.searching ? @"Попробуйте другую часть имени файла." :
		@"Создайте папку или перетащите сюда файл из Finder.";
	[self sortRows];
	if (listing.count) [table scrollRowToVisible:0];
}

- (void)refresh {
	back.enabled = browser->can_back();
	forward.enabled = browser->can_forward();
	up.enabled = browser->path() != "/";
	[self refreshFolders];
	[self refreshPath];
	[self refreshList];
}

- (void)browse {
	search.stringValue = @"";
	[self refresh];
	[window makeFirstResponder:tableScroll.hidden ? nil : table];
}

- (void)selectPath:(NSString*)path {
	const auto target = str(path);
	for (std::size_t i = 0; i < listing.count; ++i) {
		if (listing.entries[i].name != target) continue;
		[table selectRowIndexes:[NSIndexSet indexSetWithIndex:i] byExtendingSelection:NO];
		[table scrollRowToVisible:i];
		break;
	}
}

- (NSInteger)numberOfRowsInTableView:(NSTableView*)view { return listing.count; }

- (NSView*)tableView:(NSTableView*)view viewForTableColumn:(NSTableColumn*)column row:(NSInteger)row {
	const auto& entry = listing.entries[row];
	const bool folder = entry.type == EntryType::Directory;
	NSString* path = text(entry.name);
	auto* cell = [[NSTableCellView alloc] initWithFrame:NSMakeRect(0,0,column.width,34)];
	if (column != table.tableColumns.firstObject) {
		NSString* value = column == table.tableColumns.lastObject
			? (self.searching ? text(FileBrowser::parent(entry.name)) : (folder ? @"—" : text(entry.physical_path)))
			: (folder ? @"Папка" : @"Файл");
		auto* field = label(value,12);
		field.textColor = NSColor.secondaryLabelColor;
		field.lineBreakMode = NSLineBreakByTruncatingMiddle;
		place(cell,field,NSMakeRect(0,7,column.width-3,19),stretch);
		cell.textField = field;
		cell.toolTip = value;
		return cell;
	}
	auto* icon = [NSImageView imageViewWithImage:folder ? coloredSymbol(@"folder.fill",18,NSColor.systemCyanColor)
	                                                   : fileIcon(text(entry.physical_path))];
	auto* field = label(path.lastPathComponent,13,NSFontWeightMedium);
	field.lineBreakMode = NSLineBreakByTruncatingMiddle;
	place(cell,icon,NSMakeRect(7,5,24,24));
	place(cell,field,NSMakeRect(39,7,column.width-42,20),stretch);
	cell.textField = field;
	cell.imageView = icon;
	cell.toolTip = path;
	return cell;
}

- (void)tableView:(NSTableView*)view didClickTableColumn:(NSTableColumn*)column {
	if (column != table.tableColumns.firstObject) return;
	ascending = !ascending;
	[self sortRows];
}

- (void)controlTextDidChange:(NSNotification*)note {
	if (note.object == search) [self refreshList];
}

- (void)focusSearch:(id)sender { [window makeFirstResponder:search]; }
- (void)goBack:(id)sender { if (browser->back()) [self browse]; }
- (void)goForward:(id)sender { if (browser->forward()) [self browse]; }
- (void)goUp:(id)sender { browser->up(); [self browse]; }
- (void)goHome:(id)sender { browser->navigate("/"); [self browse]; }
- (void)goFolder:(FolderButton*)sender { if (browser->navigate(str(sender.path))) [self browse]; }
- (void)more:(NSButton*)sender {
	[actions popUpMenuPositioningItem:nil atLocation:NSMakePoint(0,0) inView:sender];
}

- (const FileSystemEntry*)selected {
	NSInteger row = table.clickedRow >= 0 ? table.clickedRow : table.selectedRow;
	return row >= 0 && static_cast<std::size_t>(row) < listing.count ? &listing.entries[row] : nullptr;
}

- (BOOL)validateMenuItem:(NSMenuItem*)item {
	SEL action = item.action;
	if (action == @selector(goBack:)) return back.enabled;
	if (action == @selector(goForward:)) return forward.enabled;
	if (action == @selector(goUp:)) return up.enabled;
	const auto* entry = [self selected];
	if (action == @selector(reveal:)) return entry && entry->type == EntryType::File;
	if (action == @selector(locate:)) return entry && self.searching;
	if (action == @selector(renameItem:) && [window.firstResponder isKindOfClass:NSTextView.class]) return NO;
	if (action == @selector(openItem:) || action == @selector(renameItem:) ||
	    action == @selector(moveItem:) || action == @selector(deleteItem:)) return entry != nullptr;
	return YES;
}

- (void)editName:(NSString*)path {
	auto* alert = dialog(path ? @"Переименовать" : @"Новая папка",
	                     path ? @"Изменится только имя в VFS." : [@"Расположение: " stringByAppendingString:text(browser->path())],
	                     path ? @"Переименовать" : @"Создать");
	auto* field = input(@"Имя", path ? path.lastPathComponent : @"Новая папка");
	field.frame = NSMakeRect(0,0,320,26);
	alert.accessoryView = field;
	alert.window.initialFirstResponder = field;
	while ([alert runModal] == NSAlertFirstButtonReturn) {
		const auto name = str(field.stringValue);
		auto error = path ? browser->rename(str(path), name) : browser->create(name);
		if (!error.empty()) {
			alert.informativeText = text(error);
			continue;
		}
		const auto folder = path ? FileBrowser::parent(str(path)) : browser->path();
		[self refresh];
		[self selectPath:text(FileBrowser::join(folder,name))];
		break;
	}
}

- (void)newFolder:(id)sender {
	if (self.searching) [self browse];
	[self editName:nil];
}

- (void)renameItem:(id)sender {
	if (const auto* item = [self selected]) [self editName:text(item->name)];
}

- (void)chooseSource:(id)sender {
	auto* panel = [NSOpenPanel openPanel];
	panel.canChooseDirectories = NO;
	panel.canChooseFiles = YES;
	panel.prompt = @"Выбрать";
	if ([panel runModal] != NSModalResponseOK) return;
	if (!aliasField.stringValue.length || [aliasField.stringValue isEqual:sourceField.stringValue.lastPathComponent])
		aliasField.stringValue = panel.URL.lastPathComponent;
	sourceField.stringValue = panel.URL.path;
}

- (void)linkFile:(id)sender {
	if (self.searching) [self browse];
	auto* alert = dialog(@"Привязать файл", [@"Расположение в VFS: " stringByAppendingString:text(browser->path())],
	                     @"Привязать");
	alert.icon = coloredSymbol(@"paperclip",44,NSColor.controlAccentColor);
	auto* form = [[NSView alloc] initWithFrame:NSMakeRect(0,0,394,120)];
	sourceField = input(@"~/Documents/отчёт.pdf");
	aliasField = input(@"Использовать имя оригинала");
	place(form,label(@"Путь к файлу на Mac",12,NSFontWeightMedium),NSMakeRect(0,99,350,18));
	place(form,sourceField,NSMakeRect(0,68,295,26));
	auto* choose = [NSButton buttonWithTitle:@"Обзор…" target:self action:@selector(chooseSource:)];
	place(form,choose,NSMakeRect(298,64,96,34));
	place(form,label(@"Имя в виртуальной папке",12,NSFontWeightMedium),NSMakeRect(0,36,350,18));
	place(form,aliasField,NSMakeRect(0,4,392,26));
	alert.accessoryView = form;
	alert.window.initialFirstResponder = sourceField;
	while ([alert runModal] == NSAlertFirstButtonReturn) {
		NSString* source = sourceField.stringValue.stringByExpandingTildeInPath;
		NSString* name = aliasField.stringValue.length ? aliasField.stringValue : source.lastPathComponent;
		const auto error = browser->attach(str(source),str(name));
		if (!error.empty()) {
			alert.informativeText = source.length ? text(error) : @"Выберите файл или введите путь к нему.";
			continue;
		}
		[self refresh];
		[self selectPath:text(FileBrowser::join(browser->path(),str(name)))];
		break;
	}
	sourceField = aliasField = nil;
}

- (void)moveItem:(id)sender {
	const auto* item = [self selected];
	if (!item) return;
	NSString* path = text(item->name);
	auto* alert = dialog(@"Переместить в папку", path, @"Переместить");
	auto* popup = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(0,0,360,28)];
	browser->folders([&](const std::string& folder) {
		if (folder != FileBrowser::parent(item->name) && folder != item->name &&
		    !folder.starts_with(item->name+"/")) [popup addItemWithTitle:text(folder)];
	});
	if (!popup.numberOfItems) {
		showError(@"Сначала создайте ещё одну папку для перемещения.");
		return;
	}
	alert.accessoryView = popup;
	if ([alert runModal] != NSAlertFirstButtonReturn) return;
	auto error = browser->move(str(path),str(popup.titleOfSelectedItem));
	if (!error.empty()) showError(text(error));
	else [self refresh];
}

- (void)deleteItem:(id)sender {
	const auto* item = [self selected];
	if (!item) return;
	NSString* path = text(item->name);
	NSString* message = item->type == EntryType::Directory ?
		@"Папка и всё её содержимое исчезнут из VFS. Оригиналы на Mac останутся." :
		@"Будет удалена только привязка. Файл на Mac останется.";
	auto* alert = dialog([NSString stringWithFormat:@"Удалить «%@»?",path.lastPathComponent], message, @"Удалить");
	alert.icon = coloredSymbol(@"trash",44,NSColor.systemRedColor);
	alert.buttons.firstObject.hasDestructiveAction = YES;
	if ([alert runModal] != NSAlertFirstButtonReturn) return;
	if (!browser->remove(str(path))) showError(@"Объект не найден.");
	[self refresh];
}

- (void)copyPath:(id)sender {
	const auto* item = [self selected];
	auto* board = NSPasteboard.generalPasteboard;
	[board clearContents];
	[board setString:text(item ? item->name : browser->path()) forType:NSPasteboardTypeString];
}

- (void)locate:(id)sender {
	if (const auto* item = [self selected]) {
		NSString* path = text(item->name);
		browser->navigate(FileBrowser::parent(item->name));
		[self browse];
		[self selectPath:path];
	}
}

- (void)showOriginal:(NSString*)source {
	std::error_code ec;
	if (!std::filesystem::is_regular_file(str(source),ec)) {
		showError(@"Оригинал недоступен. Возможно, его удалили или переместили на Mac.");
		return;
	}
	[NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:@[[NSURL fileURLWithPath:source]]];
}

- (void)reveal:(id)sender {
	if (const auto* item = [self selected]; item && item->type == EntryType::File)
		[self showOriginal:text(item->physical_path)];
}

- (void)openItem:(id)sender {
	if (sender == table && table.clickedRow < 0) return;
	const auto* item = [self selected];
	if (!item) return;
	if (item->type == EntryType::Directory) {
		browser->navigate(item->name);
		[self browse];
		return;
	}
	NSString* path = text(item->name);
	NSString* source = text(item->physical_path);
	auto* info = [NSAlert new];
	info.messageText = path.lastPathComponent;
	info.icon = fileIcon(source);
	info.informativeText = [NSString stringWithFormat:@"Путь в VFS\n%@\n\nОригинал на Mac\n%@",path,source];
	[info addButtonWithTitle:@"Готово"];
	[info addButtonWithTitle:@"Показать в Finder"];
	if (self.searching) [info addButtonWithTitle:@"К папке"];
	const auto result = [info runModal];
	if (result == NSAlertSecondButtonReturn) [self showOriginal:source];
	if (result == NSAlertThirdButtonReturn) [self locate:nil];
}

- (id<NSPasteboardWriting>)tableView:(NSTableView*)view pasteboardWriterForRow:(NSInteger)row {
	if (self.searching || row < 0 || static_cast<std::size_t>(row) >= listing.count) return nil;
	const auto& entry = listing.entries[row];
	auto* item = [NSPasteboardItem new];
	[item setString:text(entry.name) forType:virtualEntryType];
	return item;
}

- (BOOL)canDropEntry:(id<NSDraggingInfo>)info onRow:(NSInteger)row {
	if (self.searching || info.draggingSource != table ||
	    !(info.draggingSourceOperationMask & NSDragOperationMove) ||
	    row < 0 || static_cast<std::size_t>(row) >= listing.count ||
	    listing.entries[row].type != EntryType::Directory) return NO;
	NSString* source = [info.draggingPasteboard stringForType:virtualEntryType];
	if (!source.length) return NO;
	const auto path = str(source);
	const auto& destination = listing.entries[row].name;
	// В текущем списке видны только дети одной папки.
	return FileBrowser::parent(path) == browser->path() && path != destination;
}

- (NSDragOperation)tableView:(NSTableView*)view validateDrop:(id<NSDraggingInfo>)info
                 proposedRow:(NSInteger)row proposedDropOperation:(NSTableViewDropOperation)operation {
	// У края строки AppKit предлагает вставку между строками. Целью остаётся папка под курсором.
	if (operation == NSTableViewDropAbove)
		row = [view rowAtPoint:[view convertPoint:info.draggingLocation fromView:nil]];
	if (![self canDropEntry:info onRow:row]) return NSDragOperationNone;
	[view setDropRow:row dropOperation:NSTableViewDropOn];
	return NSDragOperationMove;
}

- (BOOL)tableView:(NSTableView*)view acceptDrop:(id<NSDraggingInfo>)info
              row:(NSInteger)row dropOperation:(NSTableViewDropOperation)operation {
	if (operation != NSTableViewDropOn || ![self canDropEntry:info onRow:row]) return NO;
	NSString* source = [info.draggingPasteboard stringForType:virtualEntryType];
	const auto destination = listing.entries[row].name;
	const auto error = browser->move(str(source),destination);
	if (!error.empty()) {
		dispatch_async(dispatch_get_main_queue(), ^{ showError(text(error)); });
		return NO;
	}
	[self refresh];
	[self selectPath:text(destination)];
	return YES;
}

- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)sender {
	if (self.searching) return NSDragOperationNone;
	const auto allowed = sender.draggingSourceOperationMask;
	return (allowed & NSDragOperationLink) ? NSDragOperationLink : (allowed & NSDragOperationCopy);
}

- (BOOL)performDragOperation:(id<NSDraggingInfo>)sender {
	if (self.searching) return NO;
	NSArray* urls = [sender.draggingPasteboard readObjectsForClasses:@[NSURL.class]
	                  options:@{NSPasteboardURLReadingFileURLsOnlyKey:@YES}];
	NSMutableArray* failures = [NSMutableArray array];
	NSString* last = nil;
	for (NSURL* url in urls) {
		const auto error = browser->attach(str(url.path),str(url.lastPathComponent));
		if (error.empty()) last = text(FileBrowser::join(browser->path(),str(url.lastPathComponent)));
		else [failures addObject:[NSString stringWithFormat:@"%@ — %@",url.lastPathComponent,text(error)]];
	}
	[self refresh];
	if (last) [self selectPath:last];
	if (failures.count) showError([failures componentsJoinedByString:@"\n"]);
	return last != nil;
}
@end

int run_browser(FileBrowser& browser) {
	@autoreleasepool {
		[NSApplication sharedApplication];
		[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
		BrowserWindow* __attribute__((objc_precise_lifetime)) controller =
			[[BrowserWindow alloc] initWithBrowser:&browser];
		NSApp.delegate = controller;
		[NSApp run];
	}
	return 0;
}
