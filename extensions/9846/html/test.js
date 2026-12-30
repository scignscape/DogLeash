alert("js");

window.addEventListener("load", function WindowLoad(event) { 

 alert("js1");
});


window.addEventListener("load", function WindowLoad(event) { 

window.webChannel = new QWebChannel(qt.webChannelTransport, function (
    channel
  ) {

   var cpp = window.webChannel.objects.JsInterface;

//      var cpp = channel.objects.JsInterface;
alert(cpp);
      cpp.log("Hello from JavaScript!!!");
  });

});


window.addEventListener("load", function WindowLoad(event) { 

 alert("js2");

// run_qh_notify("ok", "ok");
});


