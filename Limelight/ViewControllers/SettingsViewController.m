//
//  SettingsViewController.m
//  Moonlight
//
//  Created by Diego Waxemberg on 10/27/14.
//  Copyright (c) 2014 Moonlight Stream. All rights reserved.
//

#import "SettingsViewController.h"
#import "TemporarySettings.h"
#import "DataManager.h"
#import "SWRevealViewController.h"

#import <VideoToolbox/VideoToolbox.h>
#import <AVFoundation/AVFoundation.h>

@implementation SettingsViewController {
    NSInteger _bitrate;
    NSInteger _lastSelectedResolutionIndex;
    NSMutableArray<UIStackView*>* _choiceRows;
    NSArray<NSLayoutConstraint*>* _wideLayout;
    NSArray<NSLayoutConstraint*>* _uprightLayout;
    NSArray<NSLayoutConstraint*>* _activeLayout;
}

@dynamic overrideUserInterfaceStyle;

static NSString* bitrateFormat = @"%.1f Mbps";
static const int bitrateTable[] = {
    500,
    1000,
    1500,
    2000,
    2500,
    3000,
    4000,
    5000,
    6000,
    7000,
    8000,
    9000,
    10000,
    12000,
    15000,
    18000,
    20000,
    30000,
    40000,
    50000,
    60000,
    70000,
    80000,
    100000,
    120000,
    150000,
};

const int RESOLUTION_TABLE_SIZE = 7;
const int RESOLUTION_TABLE_CUSTOM_INDEX = RESOLUTION_TABLE_SIZE - 1;
CGSize resolutionTable[RESOLUTION_TABLE_SIZE];

-(int)getSliderValueForBitrate:(NSInteger)bitrate {
    int i;
    
    for (i = 0; i < (sizeof(bitrateTable) / sizeof(*bitrateTable)); i++) {
        if (bitrate <= bitrateTable[i]) {
            return i;
        }
    }
    
    // Return the last entry in the table
    return i - 1;
}

BOOL isCustomResolution(CGSize res) {
    if (res.width == 0 && res.height == 0) {
        return NO;
    }
    
    for (int i = 0; i < RESOLUTION_TABLE_CUSTOM_INDEX; i++) {
        if (res.width == resolutionTable[i].width && res.height == resolutionTable[i].height) {
            return NO;
        }
    }
    
    return YES;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    // Always run settings in dark mode because we want the light fonts
    if (@available(iOS 13.0, tvOS 13.0, *)) {
        self.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    }
    
    DataManager* dataMan = [[DataManager alloc] init];
    TemporarySettings* currentSettings = [dataMan getSettings];
    
    // Ensure we pick a bitrate that falls exactly onto a slider notch
    _bitrate = bitrateTable[[self getSliderValueForBitrate:[currentSettings.bitrate intValue]]];

    // Get the size of the screen with and without safe area insets
    UIWindow *window = UIApplication.sharedApplication.windows.firstObject;
    CGFloat screenScale = window.screen.scale;
    // The stream is always wider than tall, even when the settings are read with the phone upright
    BOOL upright = window.frame.size.height > window.frame.size.width;
    CGFloat longSide = MAX(window.frame.size.width, window.frame.size.height);
    CGFloat notch = window.safeAreaInsets.top > 24 ? window.safeAreaInsets.top : 0;
    CGFloat sides = upright ? 2 * notch : window.safeAreaInsets.left + window.safeAreaInsets.right;
    CGFloat safeAreaWidth = (longSide - sides) * screenScale;
    CGFloat fullScreenWidth = longSide * screenScale;
    CGFloat fullScreenHeight = MIN(window.frame.size.width, window.frame.size.height) * screenScale;
    
    self.resolutionDisplayView.layer.cornerRadius = 10;
    self.resolutionDisplayView.clipsToBounds = YES;
    UITapGestureRecognizer *resolutionDisplayViewTap = [[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(resolutionDisplayViewTapped:)];
    [self.resolutionDisplayView addGestureRecognizer:resolutionDisplayViewTap];
    
    resolutionTable[0] = CGSizeMake(640, 360);
    resolutionTable[1] = CGSizeMake(1280, 720);
    resolutionTable[2] = CGSizeMake(1920, 1080);
    resolutionTable[3] = CGSizeMake(3840, 2160);
    resolutionTable[4] = CGSizeMake(safeAreaWidth, fullScreenHeight);
    resolutionTable[5] = CGSizeMake(fullScreenWidth, fullScreenHeight);
    resolutionTable[6] = CGSizeMake([currentSettings.width integerValue], [currentSettings.height integerValue]); // custom initial value
    
    // Don't populate the custom entry unless we have a custom resolution
    if (!isCustomResolution(resolutionTable[6])) {
        resolutionTable[6] = CGSizeMake(0, 0);
    }
    
    NSInteger framerate;
    switch ([currentSettings.framerate integerValue]) {
        case 30:
            framerate = 0;
            break;
        default:
        case 60:
            framerate = 1;
            break;
        case 120:
            framerate = 2;
            break;
    }

    NSInteger resolution = 1;
    for (int i = 0; i < RESOLUTION_TABLE_SIZE; i++) {
        if ((int) resolutionTable[i].height == [currentSettings.height intValue]
            && (int) resolutionTable[i].width == [currentSettings.width intValue]) {
            resolution = i;
            break;
        }
    }

    // Only show the 120 FPS option if we have a > 60-ish Hz display
    bool enable120Fps = false;
    if (@available(iOS 10.3, tvOS 10.3, *)) {
        if ([UIScreen mainScreen].maximumFramesPerSecond > 62) {
            enable120Fps = true;
        }
    }
    if (!enable120Fps) {
        [self.framerateSelector removeSegmentAtIndex:2 animated:NO];
    }

    // Disable codec selector segments for unsupported codecs
#if defined(__IPHONE_16_0) || defined(__TVOS_16_0)
    if (!VTIsHardwareDecodeSupported(kCMVideoCodecType_AV1))
#endif
    {
        [self.codecSelector removeSegmentAtIndex:2 animated:NO];
    }
    if (!VTIsHardwareDecodeSupported(kCMVideoCodecType_HEVC)) {
        [self.codecSelector removeSegmentAtIndex:1 animated:NO];

        // Only enable the 4K option for "recent" devices. We'll judge that by whether
        // they support HEVC decoding (A9 or later).
        [self.resolutionSelector setEnabled:NO forSegmentAtIndex:3];
    }
    switch (currentSettings.preferredCodec) {
        case CODEC_PREF_AUTO:
            [self.codecSelector setSelectedSegmentIndex:self.codecSelector.numberOfSegments - 1];
            break;
            
        case CODEC_PREF_AV1:
            [self.codecSelector setSelectedSegmentIndex:2];
            break;
            
        case CODEC_PREF_HEVC:
            [self.codecSelector setSelectedSegmentIndex:1];
            break;
            
        case CODEC_PREF_H264:
            [self.codecSelector setSelectedSegmentIndex:0];
            break;
    }
    
    if (!VTIsHardwareDecodeSupported(kCMVideoCodecType_HEVC) || !(AVPlayer.availableHDRModes & AVPlayerHDRModeHDR10)) {
        [self.hdrSelector removeAllSegments];
        [self.hdrSelector insertSegmentWithTitle:@"Unsupported on this device" atIndex:0 animated:NO];
        [self.hdrSelector setEnabled:NO];
    }
    else {
        [self.hdrSelector setSelectedSegmentIndex:currentSettings.enableHdr ? 1 : 0];
    }
    
    [self.touchModeSelector setSelectedSegmentIndex:currentSettings.absoluteTouchMode ? 1 : 0];
    [self.touchModeSelector addTarget:self action:@selector(touchModeChanged) forControlEvents:UIControlEventValueChanged];
    [self.statsOverlaySelector setSelectedSegmentIndex:currentSettings.statsOverlay ? 1 : 0];
    [self.btMouseSelector setSelectedSegmentIndex:currentSettings.btMouseSupport ? 1 : 0];
    [self.optimizeSettingsSelector setSelectedSegmentIndex:currentSettings.optimizeGames ? 1 : 0];
    [self.framePacingSelector setSelectedSegmentIndex:currentSettings.useFramePacing ? 1 : 0];
    [self.multiControllerSelector setSelectedSegmentIndex:currentSettings.multiController ? 1 : 0];
    [self.swapABXYButtonsSelector setSelectedSegmentIndex:currentSettings.swapABXYButtons ? 1 : 0];
    [self.audioOnPCSelector setSelectedSegmentIndex:currentSettings.playAudioOnPC ? 1 : 0];
    NSInteger onscreenControls = [currentSettings.onscreenControls integerValue];
    _lastSelectedResolutionIndex = resolution;
    [self.resolutionSelector setSelectedSegmentIndex:resolution];
    [self.resolutionSelector addTarget:self action:@selector(newResolutionChosen) forControlEvents:UIControlEventValueChanged];
    [self.framerateSelector setSelectedSegmentIndex:framerate];
    [self.framerateSelector addTarget:self action:@selector(updateBitrate) forControlEvents:UIControlEventValueChanged];
    [self.onscreenControlSelector setSelectedSegmentIndex:onscreenControls];
    [self.onscreenControlSelector setEnabled:!currentSettings.absoluteTouchMode];
    [self.bitrateSlider setMinimumValue:0];
    [self.bitrateSlider setMaximumValue:(sizeof(bitrateTable) / sizeof(*bitrateTable)) - 1];
    [self.bitrateSlider setValue:[self getSliderValueForBitrate:_bitrate] animated:YES];
    [self.bitrateSlider addTarget:self action:@selector(bitrateSliderMoved) forControlEvents:UIControlEventValueChanged];
    [self updateBitrateText];
#if !TARGET_OS_TV
    [self buildLayout];
#endif
}

#if !TARGET_OS_TV
#pragma mark - Layout
// The storyboard's controls keep all the logic above; they are only moved into a new layout.

static UIColor* settingsAccent(void) {
    return [UIColor colorWithRed:0.94 green:0.24 blue:0.24 alpha:1.0];
}

- (UIStackView*) rowWithTitle:(NSString*)title views:(NSArray<UIView*>*)views {
    UILabel* label = [[UILabel alloc] init];
    label.text = title;
    label.textColor = [UIColor whiteColor];
    label.font = [UIFont systemFontOfSize:15];
    label.numberOfLines = 2;
    NSLayoutConstraint* labelWidth = [label.widthAnchor constraintEqualToConstant:132];
    labelWidth.priority = UILayoutPriorityDefaultHigh; // upright, the label takes the whole line
    labelWidth.active = YES;

    UIStackView* row = [[UIStackView alloc] initWithArrangedSubviews:[@[label] arrayByAddingObjectsFromArray:views]];
    row.axis = UILayoutConstraintAxisHorizontal;
    row.alignment = UIStackViewAlignmentCenter;
    row.spacing = 10;
    [row.heightAnchor constraintGreaterThanOrEqualToConstant:54].active = YES;
    return row;
}

- (UIStackView*) rowWithTitle:(NSString*)title choices:(UISegmentedControl*)control names:(NSArray<NSString*>*)names {
    for (NSUInteger i = 0; i < names.count && i < control.numberOfSegments; i++) {
        [control setTitle:names[i] forSegmentAtIndex:i];
    }
    control.translatesAutoresizingMaskIntoConstraints = NO;
    control.apportionsSegmentWidthsByContent = YES;
    // Seven resolutions have to fit on a small phone
    [control setTitleTextAttributes:@{NSFontAttributeName: [UIFont systemFontOfSize:12]} forState:UIControlStateNormal];
    UIStackView* row = [self rowWithTitle:title views:@[control]];
    row.layoutMarginsRelativeArrangement = YES;
    row.directionalLayoutMargins = NSDirectionalEdgeInsetsMake(8, 0, 8, 0);
    if (_choiceRows == nil) {
        _choiceRows = [NSMutableArray array];
    }
    [_choiceRows addObject:row];
    return row;
}

// A No/Yes selector shown as a switch; the selector stays the value that gets saved
- (UIStackView*) rowWithTitle:(NSString*)title toggle:(UISegmentedControl*)selector {
    UISwitch* toggle = [[UISwitch alloc] init];
    toggle.onTintColor = settingsAccent();
    toggle.on = selector.selectedSegmentIndex == 1;
    toggle.enabled = selector.isEnabled;
    toggle.accessibilityLabel = title;
    [toggle addAction:[UIAction actionWithHandler:^(UIAction* action) {
        selector.selectedSegmentIndex = ((UISwitch*)action.sender).isOn ? 1 : 0;
    }] forControlEvents:UIControlEventValueChanged];
    return [self rowWithTitle:title views:@[[[UIView alloc] init], toggle]];
}

- (UIView*) cardWithRows:(NSArray<UIView*>*)rows {
    UIStackView* stack = [[UIStackView alloc] initWithArrangedSubviews:rows];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.layoutMarginsRelativeArrangement = YES;
    stack.directionalLayoutMargins = NSDirectionalEdgeInsetsMake(2, 14, 2, 14);
    stack.backgroundColor = [UIColor colorWithRed:0.11 green:0.11 blue:0.12 alpha:1.0];
    stack.layer.cornerRadius = 12;
    return stack;
}

- (void) buildLayout {
    // self.scrollView is the root view itself: empty it (the outlets are strong) instead of hiding it
    self.view.backgroundColor = [UIColor blackColor];
    [self.view.subviews makeObjectsPerformSelector:@selector(removeFromSuperview)];

    self.bitrateSlider.translatesAutoresizingMaskIntoConstraints = NO;
    self.bitrateSlider.minimumTrackTintColor = settingsAccent();
    self.bitrateLabel.translatesAutoresizingMaskIntoConstraints = NO;
    self.bitrateLabel.textAlignment = NSTextAlignmentRight;
    self.bitrateLabel.font = [UIFont systemFontOfSize:15];
    [self.bitrateLabel.widthAnchor constraintEqualToConstant:88].active = YES;

    NSArray<UIView*>* cards = @[
        [self cardWithRows:@[
            [self rowWithTitle:@"Résolution" choices:self.resolutionSelector names:@[@"360p", @"720p", @"1080p", @"4K", @"Zone sûre", @"Plein", @"Perso"]],
            [self rowWithTitle:@"Images / s" choices:self.framerateSelector names:@[@"30", @"60", @"120"]],
            [self rowWithTitle:@"Débit" views:@[self.bitrateSlider, self.bitrateLabel]],
            [self rowWithTitle:@"Codec" choices:self.codecSelector names:@[]],
            [self rowWithTitle:@"HDR (bêta)" toggle:self.hdrSelector],
        ]],
        [self cardWithRows:@[
            [self rowWithTitle:@"Mode tactile" choices:self.touchModeSelector names:@[@"Pavé tactile", @"Écran tactile"]],
            [self rowWithTitle:@"Manette à l’écran" choices:self.onscreenControlSelector names:@[@"Non", @"Auto", @"Simple", @"Complète"]],
            [self rowWithTitle:@"Manettes" choices:self.multiControllerSelector names:@[@"Une seule", @"Auto"]],
            [self rowWithTitle:@"Inverser A/B et X/Y" toggle:self.swapABXYButtonsSelector],
            [self rowWithTitle:@"Souris Citrix X1" toggle:self.btMouseSelector],
        ]],
        [self cardWithRows:@[
            [self rowWithTitle:@"Son aussi sur le PC" toggle:self.audioOnPCSelector],
            [self rowWithTitle:@"Optimiser les jeux" toggle:self.optimizeSettingsSelector],
        ]],
        [self cardWithRows:@[
            [self rowWithTitle:@"Priorité" choices:self.framePacingSelector names:@[@"Réactivité", @"Fluidité"]],
            [self rowWithTitle:@"Statistiques" toggle:self.statsOverlaySelector],
        ]],
    ];

    UIButton* back = [UIButton buttonWithType:UIButtonTypeSystem];
    [back setTitle:@"‹ Retour" forState:UIControlStateNormal];
    back.titleLabel.font = [UIFont systemFontOfSize:17];
    back.tintColor = settingsAccent();
    back.contentHorizontalAlignment = UIControlContentHorizontalAlignmentLeft;
    [back addTarget:self.revealViewController action:@selector(revealToggle:) forControlEvents:UIControlEventTouchUpInside];
    [back.heightAnchor constraintEqualToConstant:40].active = YES;

    UILabel* title = [[UILabel alloc] init];
    title.text = @"Réglages";
    title.textColor = [UIColor whiteColor];
    title.font = [UIFont systemFontOfSize:28 weight:UIFontWeightBold];

    UIStackView* sidebar = [[UIStackView alloc] initWithArrangedSubviews:@[back, title]];
    sidebar.axis = UILayoutConstraintAxisVertical;
    sidebar.spacing = 2;
    [sidebar setCustomSpacing:10 afterView:title];

    NSMutableArray<UIButton*>* categories = [NSMutableArray array];
    void (^showCategory)(NSUInteger) = ^(NSUInteger chosen) {
        for (NSUInteger i = 0; i < cards.count; i++) {
            cards[i].hidden = i != chosen;
            categories[i].backgroundColor = i == chosen ? [UIColor colorWithWhite:0.17 alpha:1.0] : [UIColor clearColor];
        }
    };
    NSArray<NSString*>* names = @[@"Image", @"Contrôles", @"Son et jeu", @"Avancé"];
    for (NSUInteger i = 0; i < names.count; i++) {
        UIButton* category = [UIButton buttonWithType:UIButtonTypeCustom];
        [category setTitle:[@"   " stringByAppendingString:names[i]] forState:UIControlStateNormal];
        category.titleLabel.font = [UIFont systemFontOfSize:16 weight:UIFontWeightMedium];
        category.contentHorizontalAlignment = UIControlContentHorizontalAlignmentLeft;
        category.layer.cornerRadius = 10;
        [category.heightAnchor constraintEqualToConstant:42].active = YES;
        [category addAction:[UIAction actionWithHandler:^(UIAction* action) {
            showCategory(i);
        }] forControlEvents:UIControlEventTouchUpInside];
        [categories addObject:category];
        [sidebar addArrangedSubview:category];
    }
    showCategory(0);

    UIStackView* content = [[UIStackView alloc] initWithArrangedSubviews:cards];
    content.axis = UILayoutConstraintAxisVertical;
    content.translatesAutoresizingMaskIntoConstraints = NO;

    UIScrollView* scroll = [[UIScrollView alloc] init];
    [scroll addSubview:content];

    sidebar.translatesAutoresizingMaskIntoConstraints = NO;
    scroll.translatesAutoresizingMaskIntoConstraints = NO;
    // A fixed screen-sized container, so that the root scroll view never moves the layout
    UIView* screen = [[UIView alloc] init];
    screen.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:screen];
    [screen addSubview:sidebar];
    [screen addSubview:scroll];

    UILayoutGuide* frame = self.scrollView.frameLayoutGuide;
    UILayoutGuide* safe = screen.safeAreaLayoutGuide;
    // Wide: categories beside the settings. Upright: above them
    _wideLayout = @[
        [sidebar.widthAnchor constraintEqualToConstant:170],
        [scroll.leadingAnchor constraintEqualToAnchor:sidebar.trailingAnchor constant:16],
        [scroll.topAnchor constraintEqualToAnchor:screen.topAnchor],
    ];
    _uprightLayout = @[
        [sidebar.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor constant:-8],
        [scroll.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor constant:8],
        [scroll.topAnchor constraintEqualToAnchor:sidebar.bottomAnchor],
    ];

    [NSLayoutConstraint activateConstraints:@[
        [screen.leadingAnchor constraintEqualToAnchor:frame.leadingAnchor],
        [screen.trailingAnchor constraintEqualToAnchor:frame.trailingAnchor],
        [screen.topAnchor constraintEqualToAnchor:frame.topAnchor],
        [screen.bottomAnchor constraintEqualToAnchor:frame.bottomAnchor],
        [sidebar.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor constant:8],
        [sidebar.topAnchor constraintEqualToAnchor:safe.topAnchor constant:10],
        [scroll.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor constant:-8],
        [scroll.bottomAnchor constraintEqualToAnchor:screen.bottomAnchor],
        [content.topAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.topAnchor constant:16],
        [content.bottomAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.bottomAnchor constant:-16],
        [content.leadingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.leadingAnchor],
        [content.trailingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.trailingAnchor],
        [content.widthAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.widthAnchor],
    ]];
    [self fitOrientation];
}

- (void) fitOrientation {
    BOOL upright = self.view.bounds.size.height > self.view.bounds.size.width;
    NSArray<NSLayoutConstraint*>* wanted = upright ? _uprightLayout : _wideLayout;
    if (wanted == nil || wanted == _activeLayout) {
        return;
    }
    if (_activeLayout != nil) {
        [NSLayoutConstraint deactivateConstraints:_activeLayout];
    }
    [NSLayoutConstraint activateConstraints:wanted];
    _activeLayout = wanted;
    for (UIStackView* row in _choiceRows) {
        row.axis = upright ? UILayoutConstraintAxisVertical : UILayoutConstraintAxisHorizontal;
        row.alignment = upright ? UIStackViewAlignmentFill : UIStackViewAlignmentCenter;
    }
}

- (void) viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    [self fitOrientation];
}
#endif

- (void) touchModeChanged {
    // Disable on-screen controls in absolute touch mode
    [self.onscreenControlSelector setEnabled:[self.touchModeSelector selectedSegmentIndex] == 0];
}

- (void) updateBitrate {
    NSInteger fps = [self getChosenFrameRate];
    NSInteger width = [self getChosenStreamWidth];
    NSInteger height = [self getChosenStreamHeight];
    NSInteger defaultBitrate;
    
    // This logic is shamelessly stolen from Moonlight Qt:
    // https://github.com/moonlight-stream/moonlight-qt/blob/master/app/settings/streamingpreferences.cpp
    
    // Don't scale bitrate linearly beyond 60 FPS. It's definitely not a linear
    // bitrate increase for frame rate once we get to values that high.
    float frameRateFactor = (fps <= 60 ? fps : (sqrtf(fps / 60.f) * 60.f)) / 30.f;

    // TODO: Collect some empirical data to see if these defaults make sense.
    // We're just using the values that the Shield used, as we have for years.
    struct {
        NSInteger pixels;
        int factor;
    } resTable[] = {
        { 640 * 360, 1 },
        { 854 * 480, 2 },
        { 1280 * 720, 5 },
        { 1920 * 1080, 10 },
        { 2560 * 1440, 20 },
        { 3840 * 2160, 40 },
        { -1, -1 }
    };

    // Calculate the resolution factor by linear interpolation of the resolution table
    float resolutionFactor;
    NSInteger pixels = width * height;
    for (int i = 0;; i++) {
        if (pixels == resTable[i].pixels) {
            // We can bail immediately for exact matches
            resolutionFactor = resTable[i].factor;
            break;
        }
        else if (pixels < resTable[i].pixels) {
            if (i == 0) {
                // Never go below the lowest resolution entry
                resolutionFactor = resTable[i].factor;
            }
            else {
                // Interpolate between the entry greater than the chosen resolution (i) and the entry less than the chosen resolution (i-1)
                resolutionFactor = ((float)(pixels - resTable[i-1].pixels) / (resTable[i].pixels - resTable[i-1].pixels)) * (resTable[i].factor - resTable[i-1].factor) + resTable[i-1].factor;
            }
            break;
        }
        else if (resTable[i].pixels == -1) {
            // Never go above the highest resolution entry
            resolutionFactor = resTable[i-1].factor;
            break;
        }
    }

    defaultBitrate = round(resolutionFactor * frameRateFactor) * 1000;
    _bitrate = MIN(defaultBitrate, 100000);
    [self.bitrateSlider setValue:[self getSliderValueForBitrate:_bitrate] animated:YES];
    
    [self updateBitrateText];
}

- (void) newResolutionChosen {
    BOOL lastSegmentSelected = [self.resolutionSelector selectedSegmentIndex] + 1 == [self.resolutionSelector numberOfSegments];
    if (lastSegmentSelected) {
        [self promptCustomResolutionDialog];
    }
    else {
        [self updateBitrate];
        [self updateResolutionDisplayViewText];
        _lastSelectedResolutionIndex = [self.resolutionSelector selectedSegmentIndex];
    }
}

- (void) promptCustomResolutionDialog {
    UIAlertController *alertController = [UIAlertController alertControllerWithTitle:@"Enter Custom Resolution" message:nil preferredStyle:UIAlertControllerStyleAlert];

    [alertController addTextFieldWithConfigurationHandler:^(UITextField *textField) {
        textField.placeholder = @"Video Width";
        textField.clearButtonMode = UITextFieldViewModeAlways;
        textField.borderStyle = UITextBorderStyleRoundedRect;
        textField.keyboardType = UIKeyboardTypeNumberPad;
        
        if (resolutionTable[RESOLUTION_TABLE_CUSTOM_INDEX].width == 0) {
            textField.text = @"";
        }
        else {
            textField.text = [NSString stringWithFormat:@"%d", (int) resolutionTable[RESOLUTION_TABLE_CUSTOM_INDEX].width];
        }
    }];

    [alertController addTextFieldWithConfigurationHandler:^(UITextField *textField) {
        textField.placeholder = @"Video Height";
        textField.clearButtonMode = UITextFieldViewModeAlways;
        textField.borderStyle = UITextBorderStyleRoundedRect;
        textField.keyboardType = UIKeyboardTypeNumberPad;
        
        if (resolutionTable[RESOLUTION_TABLE_CUSTOM_INDEX].height == 0) {
            textField.text = @"";
        }
        else {
            textField.text = [NSString stringWithFormat:@"%d", (int) resolutionTable[RESOLUTION_TABLE_CUSTOM_INDEX].height];
        }
    }];

    [alertController addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:^(UIAlertAction *action) {
        NSArray * textfields = alertController.textFields;
        UITextField *widthField = textfields[0];
        UITextField *heightField = textfields[1];
        
        long width = [widthField.text integerValue];
        long height = [heightField.text integerValue];
        if (width <= 0 || height <= 0) {
            // Restore the previous selection
            [self.resolutionSelector setSelectedSegmentIndex:self->_lastSelectedResolutionIndex];
            return;
        }
        
        // H.264 maximum
        int maxResolutionDimension = 4096;
        if (@available(iOS 11.0, tvOS 11.0, *)) {
            if (VTIsHardwareDecodeSupported(kCMVideoCodecType_HEVC)) {
                // HEVC maximum
                maxResolutionDimension = 8192;
            }
        }
        
        // Cap to maximum valid dimensions
        width = MIN(width, maxResolutionDimension);
        height = MIN(height, maxResolutionDimension);
        
        // Cap to minimum valid dimensions
        width = MAX(width, 256);
        height = MAX(height, 256);

        resolutionTable[RESOLUTION_TABLE_CUSTOM_INDEX] = CGSizeMake(width, height);
        [self updateBitrate];
        [self updateResolutionDisplayViewText];
        self->_lastSelectedResolutionIndex = [self.resolutionSelector selectedSegmentIndex];
        
        UIAlertController *alertController = [UIAlertController alertControllerWithTitle:@"Custom Resolution Selected" message: @"Custom resolutions are not officially supported by GeForce Experience, so it will not set your host display resolution. You will need to set it manually while in game.\n\nResolutions that are not supported by your client or host PC may cause streaming errors." preferredStyle:UIAlertControllerStyleAlert];
        [alertController addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:nil]];
        [self presentViewController:alertController animated:YES completion:nil];
    }]];

    [alertController addAction:[UIAlertAction actionWithTitle:@"Cancel" style:UIAlertActionStyleCancel handler:^(UIAlertAction *action) {
        // Restore the previous selection
        [self.resolutionSelector setSelectedSegmentIndex:self->_lastSelectedResolutionIndex];
    }]];

    [self presentViewController:alertController animated:YES completion:nil];
}

- (void)resolutionDisplayViewTapped:(UITapGestureRecognizer *)sender {
    NSURL *url = [NSURL URLWithString:@"https://moonlight-stream.org/custom-resolution"];
    if ([[UIApplication sharedApplication] canOpenURL:url]) {
        [[UIApplication sharedApplication] openURL:url options:@{} completionHandler:nil];
    }
}

- (void) updateResolutionDisplayViewText {
    NSInteger width = [self getChosenStreamWidth];
    NSInteger height = [self getChosenStreamHeight];
    CGFloat viewFrameWidth = self.resolutionDisplayView.frame.size.width;
    CGFloat viewFrameHeight = self.resolutionDisplayView.frame.size.height;
    CGFloat padding = 10;
    CGFloat fontSize = [UIFont smallSystemFontSize];
    
    for (UIView *subview in self.resolutionDisplayView.subviews) {
        [subview removeFromSuperview];
    }
    UILabel *label1 = [[UILabel alloc] init];
    label1.text = @"Set PC/Game resolution: ";
    label1.font = [UIFont systemFontOfSize:fontSize];
    [label1 sizeToFit];
    label1.frame = CGRectMake(padding, (viewFrameHeight - label1.frame.size.height) / 2, label1.frame.size.width, label1.frame.size.height);

    UILabel *label2 = [[UILabel alloc] init];
    label2.text = [NSString stringWithFormat:@"%ld x %ld", (long)width, (long)height];
    [label2 sizeToFit];
    label2.frame = CGRectMake(viewFrameWidth - label2.frame.size.width - padding, (viewFrameHeight - label2.frame.size.height) / 2, label2.frame.size.width, label2.frame.size.height);

    [self.resolutionDisplayView addSubview:label1];
    [self.resolutionDisplayView addSubview:label2];
}

- (void) bitrateSliderMoved {
    assert(self.bitrateSlider.value < (sizeof(bitrateTable) / sizeof(*bitrateTable)));
    _bitrate = bitrateTable[(int)self.bitrateSlider.value];
    [self updateBitrateText];
}

- (void) updateBitrateText {
    // Display bitrate in Mbps
    [self.bitrateLabel setText:[NSString stringWithFormat:bitrateFormat, _bitrate / 1000.]];
}

- (NSInteger) getChosenFrameRate {
    switch ([self.framerateSelector selectedSegmentIndex]) {
        case 0:
            return 30;
        case 1:
            return 60;
        case 2:
            return 120;
        default:
            abort();
    }
}

- (uint32_t) getChosenCodecPreference {
    // Auto is always the last segment
    if (self.codecSelector.selectedSegmentIndex == self.codecSelector.numberOfSegments - 1) {
        return CODEC_PREF_AUTO;
    }
    else {
        switch (self.codecSelector.selectedSegmentIndex) {
            case 0:
                return CODEC_PREF_H264;
                
            case 1:
                return CODEC_PREF_HEVC;
                
            case 2:
                return CODEC_PREF_AV1;
                
            default:
                abort();
        }
    }
}

- (NSInteger) getChosenStreamHeight {
    // because the 4k resolution can be removed
    BOOL lastSegmentSelected = [self.resolutionSelector selectedSegmentIndex] + 1 == [self.resolutionSelector numberOfSegments];
    if (lastSegmentSelected) {
        return resolutionTable[RESOLUTION_TABLE_CUSTOM_INDEX].height;
    }

    return resolutionTable[[self.resolutionSelector selectedSegmentIndex]].height;
}

- (NSInteger) getChosenStreamWidth {
    // because the 4k resolution can be removed
    BOOL lastSegmentSelected = [self.resolutionSelector selectedSegmentIndex] + 1 == [self.resolutionSelector numberOfSegments];
    if (lastSegmentSelected) {
        return resolutionTable[RESOLUTION_TABLE_CUSTOM_INDEX].width;
    }

    return resolutionTable[[self.resolutionSelector selectedSegmentIndex]].width;
}

- (void) saveSettings {
    DataManager* dataMan = [[DataManager alloc] init];
    NSInteger framerate = [self getChosenFrameRate];
    NSInteger height = [self getChosenStreamHeight];
    NSInteger width = [self getChosenStreamWidth];
    NSInteger onscreenControls = [self.onscreenControlSelector selectedSegmentIndex];
    BOOL optimizeGames = [self.optimizeSettingsSelector selectedSegmentIndex] == 1;
    BOOL multiController = [self.multiControllerSelector selectedSegmentIndex] == 1;
    BOOL swapABXYButtons = [self.swapABXYButtonsSelector selectedSegmentIndex] == 1;
    BOOL audioOnPC = [self.audioOnPCSelector selectedSegmentIndex] == 1;
    uint32_t preferredCodec = [self getChosenCodecPreference];
    BOOL btMouseSupport = [self.btMouseSelector selectedSegmentIndex] == 1;
    BOOL useFramePacing = [self.framePacingSelector selectedSegmentIndex] == 1;
    BOOL absoluteTouchMode = [self.touchModeSelector selectedSegmentIndex] == 1;
    BOOL statsOverlay = [self.statsOverlaySelector selectedSegmentIndex] == 1;
    BOOL enableHdr = [self.hdrSelector selectedSegmentIndex] == 1;
    [dataMan saveSettingsWithBitrate:_bitrate
                           framerate:framerate
                              height:height
                               width:width
                         audioConfig:2 // Stereo
                    onscreenControls:onscreenControls
                       optimizeGames:optimizeGames
                     multiController:multiController
                     swapABXYButtons:swapABXYButtons
                           audioOnPC:audioOnPC
                      preferredCodec:preferredCodec
                      useFramePacing:useFramePacing
                           enableHdr:enableHdr
                      btMouseSupport:btMouseSupport
                   absoluteTouchMode:absoluteTouchMode
                        statsOverlay:statsOverlay];
}

- (void)didReceiveMemoryWarning {
    [super didReceiveMemoryWarning];
    // Dispose of any resources that can be recreated.
}


#pragma mark - Navigation

- (void)prepareForSegue:(UIStoryboardSegue *)segue sender:(id)sender {
}


@end
