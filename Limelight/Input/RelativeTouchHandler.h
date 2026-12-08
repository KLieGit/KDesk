//
//  RelativeTouchHandler.h
//  Moonlight
//
//  Created by Cameron Gutman on 11/1/20.
//  Copyright © 2020 Moonlight Game Streaming Project. All rights reserved.
//

#import "StreamView.h"

NS_ASSUME_NONNULL_BEGIN

@interface RelativeTouchHandler : UIResponder

-(id)initWithView:(StreamView*)view;

// The pointer stays on the streamed screen (desktop); games need it free
+(void)setConfined:(BOOL)confined;
+(BOOL)isConfined;

@end

NS_ASSUME_NONNULL_END
