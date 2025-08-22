/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/20 16:15:27 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/08/22 15:13:22 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpRequest.hpp"

int main() {
    std::string testRequest = 
        "GET http://localhost:8080/tienda1/imagenes/3.gif/ HTTP/1.1\r\n"
        "User-Agent: Mozilla/5.0 (compatible; Konqueror/3.5; Linux) KHTML/3.5.8 (like Gecko)\r\n"
        "Pragma: no-cache\r\n"
        "Cache-control: no-cache\r\n"
        "Accept: text/xml,application/xml,application/xhtml+xml,text/html;q=0.9,text/plain;q=0.8,"
        "image/png,*/*;q=0.5\r\n"
        "Accept-Encoding: x-gzip, x-deflate, gzip, deflate\r\n"
        "Accept-Charset: utf-8, utf-8;q=0.5, *;q=0.5\r\n"
        "Accept-Language: en\r\n"
        "Host: localhost:8080\r\n"
        "Cookie: JSESSIONID=FB018FFB06011CFABD60D8E8AD58CA21\r\n"
        "Connection: close\r\n"
        "\r\n";
    
    HttpRequest request;
    if (request.parseRequest(testRequest)) {
        request.printDebug();
    } else {
        std::cout << "Failed to parse request" << std::endl;
    }
    
    return 0;
}
