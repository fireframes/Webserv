# Error Page System

## Overview
The webserver uses a **single generic error template** (`www/error.html`) that is dynamically customized based on the error code.

## How It Works

### Template File: `www/error.html`
Contains placeholder tags that are replaced at runtime:
- `{{ERROR_CODE}}` - The HTTP error code (e.g., 404, 500)
- `{{ERROR_TITLE}}` - The error title (e.g., "Not Found")
- `{{ERROR_MESSAGE}}` - A descriptive message about the error
- `{{ICON}}` - An emoji icon representing the error
- `{{GRADIENT}}` - CSS gradient colors for styling
- `{{BUTTON_COLOR}}` - Text color for the button
- `{{SHADOW_COLOR}}` - Shadow color for the button
- `{{SHADOW_HOVER_COLOR}}` - Shadow color on hover

### Error Codes Supported
The `HttpResponse::getErrorPage()` method customizes the template for:
- **400** - Bad Request
- **403** - Forbidden
- **404** - Not Found
- **405** - Method Not Allowed
- **413** - Request Entity Too Large
- **414** - Request-URI Too Long
- **500** - Internal Server Error
- **501** - Not Implemented
- **505** - HTTP Version Not Supported

Each error has its own:
- Unique message
- Icon
- Color scheme
- Styling

## Advantages
1. **Single Source of Truth** - Only one template to maintain
2. **Consistency** - All error pages have the same structure
3. **Easy Updates** - Change the template once, affects all errors
4. **Dynamic** - Customized at runtime by the C++ server
5. **Fallback** - If template is missing, uses simple HTML fallback

## Legacy Files
The old individual error files can be safely removed:
- `www/403.html`
- `www/404.html`
- `www/500.html`

These are no longer used by the server.

## Adding New Error Codes
To add support for a new error code:

1. Add a new case in `HttpResponse::getErrorPage()` in `srcs/HttpResponse.cpp`
2. Define the custom message, icon, and colors
3. Add the status code string in `HttpResponse::statusCodeString()` if not already present

Example:
```cpp
case 429:
    errorMessage = "Too many requests. Please slow down.";
    icon = "🚦";
    gradient = "135deg, #f093fb 0%, #f5576c 100%";
    buttonColor = "white";
    shadowColor = "rgba(245,87,108,0.3)";
    shadowHoverColor = "rgba(245,87,108,0.4)";
    break;
```
